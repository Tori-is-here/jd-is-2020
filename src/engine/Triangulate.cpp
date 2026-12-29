#include "Triangulate.h"

#include <string.h>

namespace engine {

static inline Vec2 Scale(const Vec2& a, const Vec2& b)
{
    register FloatPair x = a.Load(), y = b.Load();
    register FloatPair result;
    asm { ps_mul result, x, y }
    return result;
}

static inline f32 Dot(const Vec2& a, const Vec2& b)
{
    register FloatPair x = a.Load(), y = b.Load();
    register f32 result;
    asm
    {
        ps_mul x, x, y
        ps_sum0 result, x, x, x
    }
    return result;
}

static inline FloatPair GetNormal(register FloatPair x)
{
    register FloatPair negated, result;
    asm
    {
        ps_neg negated, x
        ps_merge10 result, negated, x
    }
    return result;
}

// On which side of the line from start to end the point is
static inline f32 GetSide(const Vec2& point, const Vec2& start, const Vec2& end)
{
    FloatPair a = Subtract(point.Load(), start.Load());
    FloatPair b = GetNormal(Subtract(end.Load(), start.Load()));
    return Dot(a, b);
}

static inline f32 GetSquaredDistance(const Vec2& a, const Vec2& b)
{
    Vec2 difference = a - b;
    return Dot(difference, difference);
}

// Where an edge is, as bits for 32 places along four directions
struct EdgeBounds {
    static u32 GetPlace(f32 x)
    {
        if (x < 1.0f)
            return 0;
        if (x >= 32.0f)
            return 31;
        return u32(x);
    }
    static u32 GetBits(u32 a, u32 b)
    {
        if (a > b)
            return 2 - (1 << b) + ((1 << a) - 1) * 2;
        return 2 - (1 << a) + ((1 << b) - 1) * 2;
    }

    void Set(const Vec2& a, const Vec2& b)
    {
        m_x = GetBits(GetPlace(a.m_x), GetPlace(b.m_x));
        m_y = GetBits(GetPlace(a.m_y), GetPlace(b.m_y));
        m_diagonal = GetBits(GetPlace(0.70710677f * (a.m_x + a.m_y)), GetPlace(0.70710677f * (b.m_x + b.m_y)));
        m_antidiagonal =
            GetBits(GetPlace(0.70710677f * (32.0f + a.m_x - a.m_y)), GetPlace(0.70710677f * (32.0f + b.m_x - b.m_y)));
    }
    void Add(const EdgeBounds& x)
    {
        m_x |= x.m_x;
        m_y |= x.m_y;
        m_diagonal |= x.m_diagonal;
        m_antidiagonal |= x.m_antidiagonal;
    }

    u32 m_x;
    u32 m_y;
    u32 m_diagonal;
    u32 m_antidiagonal;
};

class EdgeTree {
public:
    static const u32 c_maxEdges = 0x400;
    static const u32 c_levels = 10;

    EdgeTree() : m_points(NULL), m_area(0.0f)
    {
        EdgeBounds* level = m_bounds;
        for (u32 i = 0; i < c_levels; ++i)
        {
            m_levels[i] = level;
            level += 1 << (c_levels - i);
        }
        m_count = 0;
    }

    void Init(const Vec2* points, u32 count);
    void AddEdge(u32 start, u32 end)
    {
        m_starts[m_count] = start;
        m_ends[m_count++] = end;
        Update(m_count - 1);
    }
    // Whether an edge between two points would cross another
    bbool Crosses(u32 start, u32 end) const;
    f32 GetArea() const { return m_area; }

private:
    void Update(u32 first);
    bbool Crosses(const Vec2& a, const Vec2& b, u32 start, u32 end) const;
    void GetBounds(EdgeBounds& bounds, u32 start, u32 end) const
    {
        Vec2 a = m_points[start] - m_offset;
        Vec2 b = m_points[end] - m_offset;
        Vec2 x = Scale(a, m_scale);
        Vec2 y = Scale(b, m_scale);
        bounds.Set(x, y);
    }
    u32 GetFirst(const EdgeBounds& bounds) const
    {
        if (m_count == 0)
            return -1;
        return 0;
    }
    u32 GetNext(const EdgeBounds& bounds, u32 i) const { return i + 1 < m_count ? i + 1 : -1; }

    EdgeBounds m_bounds[c_maxEdges * 2];
    EdgeBounds* m_levels[c_levels];  // one is for four of the level before it
    const Vec2* m_points;
    Vec2 m_min;
    Vec2 m_max;
    Vec2 m_scale;
    Vec2 m_offset;
    u32 m_starts[c_maxEdges];
    u32 m_ends[c_maxEdges];
    u32 m_count;
    f32 m_area;
};

void EdgeTree::Update(u32 first)
{
    for (u32 i = first; i < m_count; ++i)
    {
        EdgeBounds bounds;
        GetBounds(bounds, m_starts[i], m_ends[i]);
        m_levels[0][i] = bounds;
        if ((i & 3) == 0)
            m_levels[1][i >> 2] = bounds;
        else
            m_levels[1][i >> 2].Add(bounds);
        if ((i & 0xF) == 0)
            m_levels[2][i >> 4] = bounds;
        else
            m_levels[2][i >> 4].Add(bounds);
        if ((i & 0x3F) == 0)
            m_levels[3][i >> 6] = bounds;
        else
            m_levels[3][i >> 6].Add(bounds);
    }
}

void EdgeTree::Init(const Vec2* points, u32 count)
{
    m_points = points;
    m_count = count;
    m_max = points[0];
    m_min = m_max;
    for (u32 i = 0; i < count; ++i)
    {
        m_min.m_x = m_min.m_x < m_points[i].m_x ? m_min.m_x : m_points[i].m_x;
        m_min.m_y = m_min.m_y < m_points[i].m_y ? m_min.m_y : m_points[i].m_y;
        m_max.m_x = m_max.m_x > m_points[i].m_x ? m_max.m_x : m_points[i].m_x;
        m_max.m_y = m_max.m_y > m_points[i].m_y ? m_max.m_y : m_points[i].m_y;
    }
    m_offset = m_min;
    const Vec2& low = m_min;
    m_scale = m_max - low;
    m_scale.m_x = 32.0f / m_scale.m_x;
    m_scale.m_y = 32.0f / m_scale.m_y;
    m_area = 0.0f;
    u32 last = count - 1;
    for (u32 i = 0; i < count; ++i)
    {
        m_starts[i] = i;
        m_ends[i] = last;
        m_area = m_area - (m_points[i].m_x - m_points[last].m_x) * (m_points[i].m_y + m_points[last].m_y);
        last = i;
    }
    m_area *= 0.5f;
    Update(0);
}

bbool EdgeTree::Crosses(const Vec2& a, const Vec2& b, u32 start, u32 end) const
{
    static const f64 c_tolerance = 0.0005f;
    {
        f32 sideA = GetSide(a, m_points[start], m_points[end]);
        f32 sideB = GetSide(b, m_points[start], m_points[end]);
        if (sideA > c_tolerance && sideB > c_tolerance)
            return 0;
        if (sideA < -c_tolerance && sideB < -c_tolerance)
            return 0;
    }
    {
        f32 sideA = GetSide(m_points[start], a, b);
        f32 sideB = GetSide(m_points[end], a, b);
        if (sideA > c_tolerance && sideB > c_tolerance)
            return 0;
        if (sideA < -c_tolerance && sideB < -c_tolerance)
            return 0;
    }
    return 1;
}

bbool EdgeTree::Crosses(u32 start, u32 end) const
{
    EdgeBounds bounds;
    GetBounds(bounds, start, end);
    for (u32 i = GetFirst(bounds); i != -1; i = GetNext(bounds, i))
    {
        // Edges that have a point in common don't count
        if (GetSquaredDistance(m_points[start], m_points[m_starts[i]]) &&
            GetSquaredDistance(m_points[end], m_points[m_starts[i]]) &&
            GetSquaredDistance(m_points[start], m_points[m_ends[i]]) &&
            GetSquaredDistance(m_points[end], m_points[m_ends[i]]))
        {
            if (Crosses(m_points[start], m_points[end], m_starts[i], m_ends[i]))
                return 1;
        }
    }
    return 0;
}

static inline bbool IsInside(const Vec2& point, const Vec2& start, const Vec2& end, u32 reversed)
{
    f32 side = GetSide(point, start, end);
    if (reversed)
        return !(side > 0.0f);
    return !(side < 0.0f);
}

u32 Triangulate(const Vec2* points, u32 count, u16* indices)
{
    u32 reversed = 1;
    u32 rounds = 0;
    u32 next = 0;
    u32 last = count - 2;
    u32 afterNext = 1;
    u32 current = count - 1;
    u32 left = count - 3;
    u32 triangles = 0;
    if (count >= EdgeTree::c_maxEdges)
        return 0;
    if (count < 3)
        return 0;
    u32 used[EdgeTree::c_maxEdges / 32 + 1];
    memset(used, 0, sizeof(used));
    EdgeTree tree;
    tree.Init(points, count);
    if (tree.GetArea() < 0.0f)
        reversed ^= 1;
    u32 skipped = 0;
    while (left != 0)
    {
        if (!(used[next >> 5] & 1 << (next & 31)))
        {
            if (((skipped & 7) == 0 || rounds > 2) && IsInside(points[next], points[current], points[last], reversed) &&
                !tree.Crosses(next, last))
            {
                if (IsInside(points[afterNext], points[last], points[next], reversed) &&
                    IsInside(points[afterNext], points[current], points[last], reversed) &&
                    IsInside(points[afterNext], points[next], points[current], reversed))
                {
                    last = current;
                    current = next;
                }
                else
                {
                    *indices++ = next;
                    indices[1 - reversed] = current;
                    indices[reversed] = last;
                    tree.AddEdge(current, last);
                    used[current >> 5] |= 1 << (current & 31);
                    current = next;
                    indices += 2;
                    ++triangles;
                    --left;
                    skipped = 0;
                    rounds = 0;
                }
            }
            else
            {
                last = current;
                current = next;
            }
            ++skipped;
        }
        next = afterNext;
        ++afterNext;
        if (afterNext == count)
        {
            afterNext = 0;
            ++rounds;
        }
        if (rounds > 5)
            left = 0;
    }
    if (rounds > 5)
        return 0;
    // The points of the last triangle
    u32 c = -1;
    u32 a = -1;
    u32 b = -1;
    for (u32 round = 0; round < 2; ++round)
    {
        for (u32 i = 0; i < count; ++i)
        {
            if (!(used[i >> 5] & 1 << (i & 31)))
            {
                a = b;
                b = c;
                c = i;
            }
        }
    }
    if (a != -1)
    {
        *indices++ = c;
        indices[1 - reversed] = b;
        indices[reversed] = a;
        ++triangles;
    }
    return triangles;
}

}  // namespace engine

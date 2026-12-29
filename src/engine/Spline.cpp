#include "Spline.h"

#include "Serializer.h"

#include <stdio.h>

namespace engine {

static SplineKey s_defaultKey;

void SplineKey::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec3(NULL, m_position);
    serializer.SerializeF32(NULL, m_time);
    serializer.SerializeVec3(NULL, m_in);
    serializer.SerializeVec3(NULL, m_inTime);
    serializer.SerializeVec3(NULL, m_out);
    serializer.SerializeVec3(NULL, m_outTime);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_mode));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Mode_Linear, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Mode_CatmullRom, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Mode_BezierTimed, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Mode_Step, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Mode_Bezier, NULL);
    serializer.EndEnum();
}

// The names are left out of this version
const char* SplineKey::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void SplineKey::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void Spline::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Spline::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_keys, flags);
    if (flags & 0x40 && !(serializer.m_flags & Serializer::Flag_Unk4))
        AssignIds();
    serializer.SerializeU32(NULL, m_loop);
    serializer.SerializeF32(NULL, m_loopTime);
}

Spline::Spline() : m_nextId(0), m_unk10(0.0f), m_loop(Loop_None), m_loopTime(0.0f) {}

Spline::Spline(const Spline& x) : m_nextId(0), m_keys(x.m_keys), m_unk10(x.m_unk10), m_loop(x.m_loop), m_loopTime(x.m_loopTime) {}

Spline& Spline::operator=(const Spline& x)
{
    m_nextId = x.m_nextId;
    m_unk10 = x.m_unk10;
    m_loop = x.m_loop;
    m_loopTime = x.m_loopTime;
    u32 count = x.m_keys.size();
    m_keys.clear();
    for (u32 i = 0; i < count; ++i)
        m_keys.push_back(x.m_keys[i]);
    return *this;
}

void Spline::AssignIds()
{
    u32 count = m_keys.size();
    for (u32 i = 0; i < count; ++i)
    {
        m_keys[i].m_id = m_nextId;
        ++m_nextId;
    }
}

// The y at an x of a cubic Bezier curve
static f32 GetBezierValue(const Vec2& start, const Vec2& out, const Vec2& in, const Vec2& end, f32 x)
{
    f32 low = 0.0f;
    f32 high = 1.0f;
    f32 t = 0.5f;
    f32 x0 = start.m_x;
    f32 x1 = out.m_x;
    f32 u;
    f32 x2 = in.m_x;
    f32 d;
    f32 b;
    f32 a;
    f32 t2;
    f32 difference;
    f32 x3 = end.m_x;
    f32 c;
    u = 1.0f - t;
    t2 = t * t;
    b = 3.0f * (t * (u * u));
    c = 3.0f * (t2 * u);
    d = t * t2;
    a = u * (u * u);
    difference = x0 * a + x1 * b + x2 * c + x3 * d - x;
    if (difference * difference > 0.00001f)
    {
        low = Select(difference, low, t);
        high = Select(difference, t, high);
        for (u32 i = 0; difference * difference > 0.00001f && i < 20; ++i)
        {
            t = 0.5f * (high + low);
            u = 1.0f - t;
            t2 = t * t;
                    b = 3.0f * (t * (u * u));
            c = 3.0f * (t2 * u);
            d = t * t2;
            a = u * (u * u);
            difference = x0 * a + x1 * b + x2 * c + x3 * d - x;
            low = Select(difference, low, t);
            high = Select(difference, t, high);
        }
    }
    return a * start.m_y + b * out.m_y + c * in.m_y + d * end.m_y;
}

// The keys before and after the time, or -1
void Spline::FindKeys(f32 time, s32& start, s32& end) const
{
    u32 count = m_keys.size();
    if (count == 1)
    {
        start = 0;
        end = 0;
        return;
    }
    if (count == 2)
    {
        if (time >= m_keys[0].m_time)
        {
            if (time <= m_keys[1].m_time)
            {
                start = 0;
                end = 1;
            }
            else
            {
                start = 1;
                end = 1;
            }
        }
        else
        {
            start = 0;
            end = 0;
        }
        return;
    }
    const SplineKey* keys = m_keys.begin();
    s32 last = count - 1;
    s32 low = 0;
    s32 high = last;
    if (time >= keys[last].m_time)
    {
        start = last;
        end = last;
        return;
    }
    if (time < keys[0].m_time)
    {
        start = 0;
        end = 0;
        return;
    }
    for (s32 i = 0; i < s32(count); ++i)
    {
        s32 middle = (high + low) / 2;
        s32 next = middle + 1 < last ? middle + 1 : last;
        if (keys[middle].m_time <= time)
        {
            if (keys[next].m_time >= time)
            {
                start = middle;
                end = next;
                return;
            }
            low = next;
        }
        else
            high = middle;
    }
    start = -1;
    end = -1;
}

bbool Spline::GetValue(f32 time, f32& value) const
{
    Vec3 x;
    bbool result = GetValue(time, x);
    value = x.m_x;
    return result;
}

bbool Spline::GetValue(f32 time, Vec2& value) const
{
    Vec3 x;
    bbool result = GetValue(time, x);
    value = reinterpret_cast<const Vec2&>(x);
    return result;
}

static inline f32 Modulo(f32 x, f32 y)
{
    s32 quotient = s32(x / y);
    s32 count = x >= 0.0f ? quotient : quotient - 1;
    f32 result = x - y * f32(count);
    bbool outside = result <= 0.0f || result >= y;
    if (outside)
        result = 0.0f;
    return result;
}

static inline s32 Clamp(s32 x, s32 low, s32 high)
{
    if (x < low)
        return low;
    if (x > high)
        return high;
    return x;
}

static inline Vec3 GetCatmullRomPoint(const Vec3& before, const Vec3& start, const Vec3& end, const Vec3& after, f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 a = 0.5f * (-t3 + 2.0f * t2 - t);
    f32 b = 0.5f * (3.0f * t3 - 5.0f * t2 + 2.0f);
    f32 c = 0.5f * (-3.0f * t3 + 4.0f * t2 + t);
    f32 d = 0.5f * (t3 - t2);
    return a * before + b * start + c * end + d * after;
}

static inline Vec3 GetBezierPoint(const Vec3& start, const Vec3& out, const Vec3& in, const Vec3& end, f32 t)
{
    f32 u = 1.0f - t;
    return u * (u * u) * start + u * (3.0f * t * u) * out + u * (3.0f * t * t) * in + t * (t * t) * end;
}

bbool Spline::GetValue(f32 time, Vec3& value) const
{
    if (m_loopTime > 0.0f && time > m_loopTime)
    {
        switch (m_loop)
        {
        case Loop_PingPong:
            if (s32(time / m_loopTime) & 1)
            {
                time = m_loopTime - Modulo(time, m_loopTime);
                break;
            }
        case Loop_Repeat:
            time = Modulo(time, m_loopTime);
            break;
        }
    }
    s32 startIndex;
    s32 endIndex;
    FindKeys(time, startIndex, endIndex);
    if (startIndex < 0 || endIndex < 0)
        return 0;
    const SplineKey& start = m_keys[startIndex];
    const SplineKey& end = m_keys[endIndex];
    if (startIndex == endIndex)
    {
        value = end.m_position;
        return 1;
    }
    f32 elapsed = time - start.m_time;
    if (elapsed < 0.0f)
        elapsed = 0.0f;
    f32 duration = end.m_time - start.m_time;
    if (duration <= 0.0f)
    {
        value = end.m_position;
        return 1;
    }
    f32 t = elapsed / duration;
    switch (start.m_mode)
    {
    case SplineKey::Mode_Step:
        if (t >= 1.0f)
            value = end.m_position;
        else
            value = start.m_position;
        return 1;
    case SplineKey::Mode_Linear:
        if (t >= 1.0f)
        {
            value = end.m_position;
            return t <= 1.00001f;
        }
        value = start.m_position + t * (end.m_position - start.m_position);
        return 1;
    case SplineKey::Mode_CatmullRom:
    {
        s32 last = m_keys.size() - 1;
        s32 before = startIndex - 1;
        before = Clamp(before, 0, last);
        s32 after = startIndex + 2;
        after = Clamp(after, 0, last);
        value = GetCatmullRomPoint(
            m_keys[before].m_position, start.m_position, end.m_position, m_keys[after].m_position, t);
        return 1;
    }
    case SplineKey::Mode_Bezier:
    {
        Vec3 out = start.m_position + start.m_out;
        Vec3 in = end.m_position - end.m_in;
        value = GetBezierPoint(start.m_position, out, in, end.m_position, t);
        return 1;
    }
    case SplineKey::Mode_BezierTimed:
    {
        Vec3 out = start.m_position + start.m_out;
        Vec3 in = end.m_position - end.m_in;
        value.m_x = GetBezierValue(Vec2(start.m_time, start.m_position.m_x), Vec2(start.m_time + start.m_outTime.m_x, out.m_x),
            Vec2(end.m_time - end.m_inTime.m_x, in.m_x), Vec2(end.m_time, end.m_position.m_x), time);
        value.m_y = GetBezierValue(Vec2(start.m_time, start.m_position.m_y), Vec2(start.m_time + start.m_outTime.m_y, out.m_y),
            Vec2(end.m_time - end.m_inTime.m_y, in.m_y), Vec2(end.m_time, end.m_position.m_y), time);
        value.m_z = GetBezierValue(Vec2(start.m_time, start.m_position.m_z), Vec2(start.m_time + start.m_outTime.m_z, out.m_z),
            Vec2(end.m_time - end.m_inTime.m_z, in.m_z), Vec2(end.m_time, end.m_position.m_z), time);
        return 1;
    }
    }
    return 1;
}

}  // namespace engine
#pragma inline_max_size(450)
#include "Actor.h"
#include "Engine.h"
#include "Frise.h"
#include "GameEvent.h"
#include "GfxAdapter.h"
#include "Random.h"
#include "Scene.h"
#include "SpawnInfo.h"
#include "WorldManager.h"

#include <math.h>

namespace engine {

// The surface of a fluid: how it is saved, and how it moves

// Another object makes an effect. The name is known
class EventPlayFX : public GameEvent {
public:
    static const u32 c_id = 0x652C45A0;

    EventPlayFX() : m_unk14(1), m_position(Vec3::c_zero), m_hasPosition(0), m_unk28(0) {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    void SetName(const StringId& x) { m_name = x; }
    void SetPosition(const Vec3& x)
    {
        m_position = x;
        m_hasPosition = 1;
    }

private:
    StringId m_name;
    u32 m_unk14;
    Vec3 m_position;
    bbool m_hasPosition;
    u32 m_unk28;
};

// Asks an object where it touches a fluid
class EventUnk522B8E1C : public GameEvent {
public:
    static const u32 c_id = 0x522B8E1C;

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const Vec2& GetPosition() const { return m_position; }

private:
    Vec2 m_position;
};

// Tells an object in a fluid that the lines of the fluid have moved. The name is known
class EventFluidCollisionPolylineChanged : public GameEvent {
public:
    static const u32 c_id = 0xE6C4F183;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return new (MemoryId_Serializer) EventFluidCollisionPolylineChanged; }
};

static RandomGenerator s_random(0, 548);

// The same as IsNearlyEqual, but compiled in another way
static inline bool IsNear(const f32& a, const f32& b, f32 tolerance) { return AbsSingle(a - b) <= tolerance; }
static inline bool IsNear(const Vec2& a, const Vec2& b, f32 tolerance)
{
    return IsNear(a.m_x, b.m_x, tolerance) && IsNear(a.m_y, b.m_y, tolerance);
}

template <u32 N>
inline void SerializeArray(Serializer& serializer, FixedArray<Vec2, N>& x)
{
    serializer.DescribeArray(NULL, 0, "Vec2d", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            x.SetSize(count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeVec2("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = x.GetSize();
        serializer.WriteCount(NULL, count);
        if (count)
        {
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeVec2("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

template <u32 N>
inline void SerializeArray(Serializer& serializer, FixedArray<ColorInteger, N>& x)
{
    serializer.DescribeArray(NULL, 0, "ColorInteger", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            x.SetSize(count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeColorInteger("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = x.GetSize();
        serializer.WriteCount(NULL, count);
        if (count)
        {
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeColorInteger("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

void FluidSide::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

#pragma push
#pragma inline_max_size(1000)
void FluidSide::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeArray(serializer, m_corners);
    SerializeArray(serializer, m_texturePositions);
    SerializeArray(serializer, m_colors);
    serializer.SerializeVec2(NULL, m_unk16C);
    serializer.SerializeU32(NULL, m_unk174);
    serializer.SerializeF32(NULL, m_depth);
    serializer.SerializeU32(NULL, m_unk234);
    serializer.SerializeF32(NULL, m_unk238);
    serializer.SerializeF32(NULL, m_length);
    serializer.SerializeF32(NULL, m_height);
    serializer.SerializeF32(NULL, m_angle);
    serializer.SerializeVec3(NULL, m_unk248);
    serializer.SerializeVec2(NULL, m_unk254);
    SerializeVector(serializer, m_lines, flags);
    SerializeMember(serializer, m_outline, flags);
    SerializeMember(serializer, m_localBounds, flags);
    SerializeMember(serializer, m_bounds, flags);
}

#pragma pop

void FluidLayer::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FluidLayer::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_index);
    SerializeMember(serializer, m_config, flags);
    SerializeMember(serializer, m_transform, flags);
    serializer.SerializeF32(NULL, m_scale);
    SerializeVector(serializer, m_parts, flags);
}

void FluidSurface::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FluidSurface::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        SerializeVector(serializer, m_sides, flags);
        SerializeVector(serializer, m_layers, flags);
        serializer.SerializeS32(NULL, m_unk60);
        serializer.SerializeF32(NULL, m_unk64);
        SerializeVector(serializer, m_parts, flags);
    }
    serializer.EndCondition();
}

static inline void SetMatrix(FluidPatch& patch, const Matrix44& matrix) { patch.m_matrix = matrix; }

static inline Vec3 GetLayerPosition(const FluidSide& side, const Vec2& low, f32 height, f32 width, f32 scale)
{
    Vec3 offset = scale * side.m_unk248;
    f32 depth = side.m_depth;
    Vec2 direction = GetDirection(side.m_angle);
    Vec3 position(low + Rotate(Vec2::c_up, direction) * height * width, depth);
    return position + offset;
}

// The side's own points are two in each vector of the patch
void FluidSide::MakePatch(const FluidLayerConfig& config, const Vector<FluidPartConfig>& parts, const Vec2Triple& transform, FluidPatch& patch, f32 scale)
{
    if (GetWave(0).GetSize() == 0)
        return;
    u32 count = m_unk234;
    Vec2 low = transform.Transform(m_corners[0]);
    Vec2 high = transform.Transform(m_corners[1]);
    Vec2 end = transform.Transform(m_corners[2]);
    Vec2 start = MixPairs(low, high, config.m_unk18);
    static Vec2 s_points[130];
    Vec2 toEnd = end - low;
    Vec2 toStart = start - low;

    f32 startSum = 0.0f;
    f32 endSum = 0.0f;
    f32 inverse = 1.0f / (m_unk238 * m_unk238);
    Vec2 bottom = m_corners[2] - m_corners[0];
    f32 startScale = 0.015625f * (inverse * Dot(m_corners[1] - m_corners[0], bottom));
    f32 endScale = 0.015625f * (inverse * Dot(m_corners[3] - m_corners[2], bottom));
    u32 partCount = parts.size();
    for (u32 i = 0; i < partCount; ++i)
    {
        SmallVector<Vec2, 1, 5>& wave = GetWave(i);
        startSum += wave[0].m_y;
        endSum += wave[count].m_y;
    }
    startScale *= 1.0f + startSum;
    endScale *= 1.0f + endSum;
    f32 height = config.m_unk0;
    if (config.m_unk8 == 1)
        height *= -1.0f;
    {
        SmallVector<Vec2, 1, 5>& wave = GetWave(0);
        for (u32 i = 0; count >= i; ++i)
        {
            f32 y = wave[i].m_y;
            s_points[i].m_x = f32(m_unk20C[i]);
            s_points[i].m_y = height * wave[i].m_y;
        }
    }
    for (u32 j = 1; j < partCount; ++j)
    {
        SmallVector<Vec2, 1, 5>& wave = GetWave(j);
        for (u32 i = 0; count >= i; ++i)
            s_points[i].m_y += height * wave[i].m_y;
    }

    FixedArray<Vec2, 4> positions = m_texturePositions;
    Matrix44 matrix;
    if (config.m_unk8 == 0)
    {
        matrix.SetRotationZ(m_angle - 1.5707964f);
        f32 width = config.m_unk10;
        f32 size = m_height;
        matrix.Scale(Vec3(size * width, 64.0f * m_length / f32(count), 1.0f));
        matrix.SetPosition(GetLayerPosition(*this, low, size, width, config.m_depth));
        Vec2 textureOffset = m_unk254 * config.m_depth;
        for (u32 i = 0; i < 4; ++i)
            positions[i] += textureOffset;
        if (config.m_unkC)
        {
            positions[1].m_y = 0.25f * positions[1].m_y + 0.75f * positions[0].m_y;
            positions[3].m_y = 0.25f * positions[3].m_y + 0.75f * positions[2].m_y;
        }
    }
    else
    {
        matrix.SetRotationZ(-1.5707964f);
        Matrix44 rotation;
        rotation.SetRotationX(-1.5707964f * f32(config.m_unk8));
        Multiply(matrix, matrix, rotation);
        rotation.SetRotationZ(m_angle);
        Multiply(matrix, matrix, rotation);
        matrix.Scale(Vec3(config.m_unk10 * scale, 64.0f * m_length / f32(count), m_height));
        matrix.SetPosition(Vec3(start - toEnd * (Dot(toStart, toEnd) / (m_length * m_length)), m_depth + config.m_unk1C));
        if (config.m_unkC)
        {
            FixedArray<Vec2, 4> mixed = positions;
            if (config.m_unk8 == -1)
            {
                f32 place = 0.25f + 0.75f * (config.m_unk14 - config.m_unk10) / config.m_unk14;
                mixed[0].m_y = place * positions[1].m_y + (1.0f - place) * positions[0].m_y;
                mixed[2].m_y = place * positions[3].m_y + (1.0f - place) * positions[2].m_y;
                positions[0] = mixed[1];
                positions[1] = mixed[0];
                positions[2] = mixed[3];
                positions[3] = mixed[2];
            }
            else
            {
                f32 place = 0.25f + 0.75f * config.m_unk10 / config.m_unk14;
                mixed[0].m_y = 0.25f * positions[1].m_y + 0.75f * positions[0].m_y;
                mixed[2].m_y = 0.25f * positions[3].m_y + 0.75f * positions[2].m_y;
                mixed[1].m_y = place * positions[1].m_y + (1.0f - place) * positions[0].m_y;
                mixed[3].m_y = place * positions[3].m_y + (1.0f - place) * positions[2].m_y;
                positions = mixed;
            }
        }
    }

    SetMatrix(patch, matrix);
    u32 colorCount = m_colors.GetSize();
    Color* colors = patch.m_colors;
    for (u32 i = 0; i < colorCount; ++i)
    {
        Color color = m_colors[i].GetColor();
        colors[i].m_r = color.m_r;
        colors[i].m_g = color.m_g;
        colors[i].m_b = color.m_b;
        colors[i].m_a = color.m_a;
    }

    s32 pointCount = count + 1;
    FluidVector* vectors = patch.m_points;
    s32 vectorCount = 0;
    s32 rest = pointCount % 2;
    if (rest)
        --pointCount;
    for (s32 i = 0; i < pointCount; ++vectorCount)
    {
        vectors[vectorCount].m_x = s_points[i].m_x;
        vectors[vectorCount].m_y = s_points[i++].m_y;
        vectors[vectorCount].m_z = s_points[i].m_x;
        vectors[vectorCount].m_w = s_points[i++].m_y;
    }
    if (rest)
    {
        FluidVector& vector = vectors[vectorCount];
        vector.m_x = s_points[pointCount].m_x;
        vector.m_y = s_points[pointCount].m_y;
        vector.m_z = 0.0f;
        vector.m_w = 0.0f;
        ++pointCount;
        ++vectorCount;
    }
    patch.m_pointCount = pointCount;
    patch.m_vectorCount = vectorCount;
    patch.m_startScale = startScale;
    patch.m_endScale = endScale;
    patch.m_lastPoint = f32(count);
    for (u32 i = 0; i < 4; ++i)
    {
        patch.GetTexturePositions()[i].m_x = positions[i].m_x;
        patch.GetTexturePositions()[i].m_y = positions[i].m_y;
    }
}

static inline void SetUpLine(FluidLine& line, u32 points, FriseConfig* config)
{
    line.m_unkC = points / config->m_fluid.m_wavePointsPerLine;
    if (line.m_unkC == 0)
        line.m_unkC = 1;
    line.m_unk20 = (line.m_unk18 - line.m_unk10) * Vec2(1.0f / f32(line.m_unkC));
    line.m_unk28 = GetNormal(line.m_unk20);
    line.m_unk28.Normalize();
}

// After its corners have changed
void FluidSide::UpdateShape(FriseConfig* config, u32 flags)
{
    if (flags & Flag_Unk1)
    {
        m_unk238 = Sqrt(GetSquaredLength(SubtractPairs(m_corners[2], m_corners[0])));
        m_unk234 = u32(f32(ceil(m_unk238 / config->m_fluid.m_waveDistance)));
        if (m_unk234 >= 0x81)
            m_unk234 = 0x80;
        if (m_unk234 < 1)
            m_unk234 = 1;
        m_unk174 = 8;
        while (m_unk174 < m_unk234)
            m_unk174 *= 2;
    }
    if (flags & Flag_Unk2)
    {
        m_outline.m_unk10 = m_corners[0] + (m_corners[1] - m_corners[0]) * config->m_origin;
        m_outline.m_unk18 = m_corners[2] + (m_corners[3] - m_corners[2]) * config->m_origin;
        SetUpLine(m_outline, m_unk234, config);
    }
    if (flags & Flag_Solid)
    {
        u32 count = (config->m_kind == FriseConfig::Kind_Unk7) + 1;
        for (u32 i = 0; i < count; ++i)
        {
            FluidLine& line = m_lines[i];
            f32 height = config->m_collision.m_height;
            if (i == 0)
            {
                line.m_unk10 = MixPairs(m_corners[0], m_corners[1], height);
                line.m_unk18 = MixPairs(m_corners[2], m_corners[3], height);
            }
            else
            {
                line.m_unk18 = MixPairs(m_corners[0], m_corners[1], height);
                line.m_unk10 = MixPairs(m_corners[2], m_corners[3], height);
            }
            SetUpLine(line, m_unk234, config);
        }
    }
}

void FluidSide::AddPoints(PointList& points, u32 flags, u32 line)
{
    const FluidLine* from;
    if (flags & Flag_Unk2)
        from = &m_outline;
    else if (flags & Flag_Solid)
        from = &m_lines[line];
    else
        return;
    s32 count = from->m_unkC - 1;
    if (count < 1)
        count = 1;
    Vec2 position = from->m_unk10;
    for (s32 i = 0; i < count; ++i)
    {
        points.Add(position, -1);
        position += from->m_unk20;
    }
    if (flags & Flag_Solid)
        points.Add(from->m_unk18, -1);
}

void FluidSurface::SetFrise(Pickable* object)
{
    if (object)
        m_frise = object->GetHandle();
}

FluidSurface::~FluidSurface() { ReleaseWaveMakers(); }

void FluidSurface::ReleaseWaveMakers()
{
    for (u32 i = 0; i < 3; ++i)
    {
        for (u32 j = 0; j < m_waveMakers[i].GetSize(); ++j)
        {
            FluidWaveMaker* maker = m_waveMakers[i][j];
            --maker->m_referenceCount;
            if (maker->m_referenceCount == 0)
                delete maker;
        }
        m_waveMakers[i].Clear();
    }
}

void FluidSurface::AddObject(ObjectReference object)
{
    if (m_unk4C.Find(object) < 0)
        m_unk4C.Add(object);
}

void FluidSurface::RemoveObject(ObjectReference object)
{
    s32 i = m_unk4C.Find(object);
    if (i >= 0)
        m_unk4C.RemoveAt(i);
}

void FluidSurface::AddMover(ObjectReference object, const Vec2& speed, f32 radius, f32 scale, f32 direction, u32 unk1, u32 isSilent)
{
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    Pickable* pickable = static_cast<Pickable*>(object.GetValid());
    if (!pickable)
        return;
    for (u32 i = 0; i < m_movers.GetSize(); ++i)
    {
        if (m_movers[i].m_object == object)
            return;
    }
    m_movers.Add(FluidMover());
    FluidMover& mover = m_movers[m_movers.GetSize() - 1];
    mover.m_object = object;
    mover.m_position = pickable->GetPosition2();
    mover.m_radius = radius;
    mover.m_scale = scale;
    mover.m_direction = direction;
    mover.m_unk1C = unk1;
    mover.m_strength = config->m_fluid.m_enterStrength;
    if (!m_unk60)
    {
        Vec2 position = pickable->GetPosition2();
        u32 side, point;
        MakeWave(position, mover.m_strength, 0, side, point, scale * Sqrt(GetSquaredLength(speed)), radius, 1.0f, direction);
        if (!isSilent)
            SendEvent(side, point, 0);
    }
}

void FluidSurface::RemoveMover(ObjectReference object, const Vec2& speed, u32 isSilent)
{
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    for (u32 i = 0; i < m_movers.GetSize(); ++i)
    {
        FluidMover& mover = m_movers[i];
        if (mover.m_object == object)
        {
            Pickable* pickable = static_cast<Pickable*>(object.GetValid());
            if (pickable && !m_unk60)
            {
                mover.m_strength = config->m_fluid.m_leaveStrength;
                Vec2 position = pickable->GetPosition2();
                u32 side, point;
                MakeWave(position, mover.m_strength, 0, side, point, mover.m_scale * Sqrt(GetSquaredLength(speed)), mover.m_radius, -1.0f, mover.m_direction);
                if (!isSilent)
                    SendEvent(side, point, 1);
            }
            m_movers.RemoveAt(i);
            return;
        }
    }
}

void FluidSurface::Hit(const Vec2& position, u32 isRandom, f32 force, f32 radius, f32 direction)
{
    f32 strength = 1.0f;
    Vec2 at = position;
    u32 side, point;
    MakeWave(at, strength, isRandom, side, point, force, radius, 1.0f, direction);
    SendEvent(side, point, 3);
}

// From one point to others, in one direction. It gets lower with the distance,
// and goes on in the next sides
void FluidSurface::SpreadWave(Frise* frise, FriseConfig* config, s32 side, s32 start, s32 first, s32 last, s32 step, bbool isRandom, s32 width, f32 force)
{
    for (s32 i = first; i != last; i += step)
    {
        s32 index = side;
        s32 point = i;
        while (point < 0)
        {
            --index;
            if (index < 0)
            {
                if (!frise->GetPoints().IsLoop())
                    return;
                index = m_sides.size() - 1;
            }
            point = m_sides[index].m_unk234 + point + 1;
        }
        while (point > s32(m_sides[index].m_unk234))
        {
            point -= m_sides[index].m_unk234 + 1;
            ++index;
            if (index >= s32(m_sides.size()))
            {
                if (!frise->GetPoints().IsLoop())
                    return;
                index = 0;
            }
        }
        FluidSide& x = m_sides[index];
        if (point < s32(x.m_unk17C[0].GetSize()))
        {
            Vec2& wave = x.m_unk17C[0][point];
            if (isRandom)
                {
                f32 added = force * s_random.GetFloat();
                wave.m_y += added;
            }
            else
            {
                f32 distance = f32(i - start) / f32(width);
                distance *= distance;
                wave.m_y += force * (1.0f - distance);
            }
            if (wave.m_y > config->m_fluid.m_highestWave)
                wave.m_y = config->m_fluid.m_highestWave;
            if (wave.m_y < config->m_fluid.m_lowestWave)
                wave.m_y = config->m_fluid.m_lowestWave;
        }
    }
}

// At the side that is nearest to the position
void FluidSurface::MakeWave(Vec2& position, f32& strength, bbool isRandom, u32& side, u32& point, f32 force, f32 radius, f32 unk, f32 direction)
{
    Frise* frise = GetFrise();
    side = -1;
    point = -1;
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    position -= frise->GetPosition2();
    s32 count = 0;
    if (radius > 0.0f)
        count = s32(f32(ceil(radius * config->m_fluid.m_waveWidth / config->m_fluid.m_waveDistance)));
    if (count == 0)
        count = 1;

    bbool isFlat = 0;
    f32 best = 1e30f;
    if (m_unk60)
    {
        isFlat = 1;
        s32 edgeCount = frise->GetPoints().GetSize() - 1;
        for (s32 i = 0; i < edgeCount; ++i)
        {
            if (Abs(frise->GetPoints().GetPoints()[i].m_direction.m_x) < 0.995f)
                isFlat = 0;
        }
    }
    f32 place = 0.0f;
    if (isFlat)
    {
        for (u32 i = 0; i < m_sides.size(); ++i)
        {
            FluidSide& x = m_sides[i];
            f32 offset = position.m_x - x.m_corners[1].m_x;
            f32 length = x.m_corners[3].m_x - x.m_corners[1].m_x;
            if (length == 0.0f)
                continue;
            f32 current = offset / length;
            if (current >= -0.001f && current <= 1.001f)
            {
                f32 distance = AbsSingle(position.m_y - x.m_corners[1].m_y);
                if (distance < best)
                {
                    side = i;
                    best = distance;
                    place = Clamp(current, 0.0f, 1.0f);
                }
            }
        }
    }
    else
    {
        for (u32 i = 0; i < m_sides.size(); ++i)
        {
            FluidSide& x = m_sides[i];
            Vec2 lowDirection = x.m_corners[2] - x.m_corners[0];
            lowDirection.Normalize();
            Vec2 toLow = x.m_corners[2] - position;
            Vec2 nearest = x.m_corners[2] - lowDirection * Dot(toLow, lowDirection);
            if (Dot(nearest - x.m_corners[0], lowDirection) >= 0.0f && Dot(nearest - x.m_corners[2], lowDirection) <= 0.0f)
            {
                Vec2 toHigh = x.m_corners[3] - position;
                Vec2 highDirection = x.m_corners[3] - x.m_corners[1];
                highDirection.Normalize();
                Vec2 fromLow = toLow - lowDirection * Dot(toLow, lowDirection);
                Vec2 fromHigh = toHigh - highDirection * Dot(toHigh, highDirection);
                f32 distance;
                if (m_unk60)
                {
                    Vec2 normal = GetNormal(highDirection);
                    distance = Dot(toHigh, normal);
                    if (distance < 0.0f)
                        distance = 0.0f;
                }
                else if (Dot(fromLow, fromHigh) < 0.0f)
                    distance = 0.0f;
                else
                    distance = Min(Sqrt(GetSquaredLength(fromLow)), Sqrt(GetSquaredLength(fromHigh)));
                if (distance < best)
                {
                    side = i;
                    best = distance;
                }
            }
        }
    }

    f32 old = strength;
    strength = (config->m_fluid.m_waveReach - best) / config->m_fluid.m_waveReach;
    f32 factor = Max(strength, old);
    if (side != u32(-1) && factor > 0.0f)
    {
        FluidSide& x = m_sides[side];
        if (isFlat)
            point = u32(f32(x.m_unk234) * place);
        else
        {
            Vec2 edge = x.m_corners[2] - x.m_corners[0];
            Vec2 edgeDirection = edge;
            edgeDirection.Normalize();
            Vec2 nearest = x.m_corners[2] - edgeDirection * Dot(x.m_corners[2] - position, edgeDirection);
            f32 length = Sqrt(GetSquaredLength(edge));
            f32 distance = Sqrt(GetSquaredLength(nearest - x.m_corners[0]));
            point = u32(f32(x.m_unk234) * (distance / length));
        }
        if (m_unk60)
            force = -direction * m_unk64 * factor;
        else
            force = unk * (factor * (config->m_fluid.m_waveStrength * force));
        f32 highest = LimitBelow(config->m_fluid.m_maxWave, 0.0f);
        if (force < -highest)
            force = -highest;
        else if (force > highest)
            force = highest;
        s32 width = Max(count, s32(2));
        SpreadWave(frise, config, side, point, point, point + width, 1, isRandom, width, force);
        SpreadWave(frise, config, side, point, point - 1, point - width, -1, isRandom, width, force);
    }
}

void FluidSurface::ResetHeights()
{
    for (u32 i = 0; i < m_parts.size(); ++i)
        SetHeight(i, 1.0f);
}

void FluidSurface::ApplyWaveMakers(Frise* frise, FriseConfig* config)
{
    for (u32 i = 0; i < m_sides.size(); ++i)
    {
        FluidSide& side = m_sides[i];
        if (side.m_unk17C[0].GetSize())
        {
            u32 count = side.m_unk234;
            for (u32 j = 0; count >= j; ++j)
                side.m_unk20C[j] = 0;
            for (u32 j = 0; count >= j; ++j)
                side.m_unk220[j] = 0;
        }
    }
    for (u8 wave = 0; wave < config->m_fluid.m_waveCount; ++wave)
    {
        SmallVector<FluidWaveMaker*, 1, 5>& makers = m_waveMakers[wave];
        for (u32 i = 0; i < m_sides.size(); ++i)
        {
            FluidSide& side = m_sides[i];
            SmallVector<Vec2, 1, 5>& points = side.m_unk17C[wave];
            if (points.GetSize() == 0)
                continue;
            u32 count = side.m_unk234;
            Vec2 position = side.m_corners[0] + frise->GetPosition2();
            Vec2 step = (side.m_corners[2] - side.m_corners[0]) * Vec2(1.0f / f32(count));
            for (u32 point = 0; point <= count; ++point)
            {
                f32 added = 0.0f;
                f32 most = 0.0f;
                bbool isReplaced = 0;
                u32 unk1 = 0;
                u32 unk2 = 0;
                u8 part = 0;
                u32 makerCount = makers.GetSize();
                for (u32 j = 0; j < makerCount; ++j)
                {
                    FluidWaveMaker* maker = makers[j];
                    bbool replaces = 0;
                    f32 weight = 0.0f;
                    u32 flag1 = 0;
                    u32 flag2 = 0;
                    added += maker->GetHeight(Dot(position, maker->m_direction), replaces, weight, flag1, flag2);
                    if (replaces)
                    {
                        isReplaced = 1;
                        part = wave;
                        unk1 |= flag1;
                        unk2 |= flag2;
                        most = LimitAbove(Max(most, 2.0f * weight), 1.0f);
                    }
                }
                if (isReplaced)
                {
                    f32& height = points[point].m_y;
                    height = added * most + (1.0f - most) * height;
                }
                if (unk1)
                {
                    side.m_unk20C[point] = part;
                    if (unk2)
                    side.m_unk220[point] = part;
                }
                position += step;
            }
        }
    }
}

void FluidSurface::Update(f32 time)
{
    if (!m_sides.size())
        return;
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    Vec2Triple transform;
    transform.Set(frise->GetPosition2(), GetDirection(frise->GetAngle()), frise->GetScale(), frise->IsFlipped());
    MoveTextures(time);
    ApplyWaveMakers(frise, config);
    MakeWaves(config);
    UpdateMovers();
    DampEnds(config);
    MoveWaves(frise, config);
    BlendWaves(config);
    MoveLines(frise, config, transform);
    MoveOutline(frise, config, transform);
}

// The ones that there aren't yet
void FluidSurface::MakeWaves(FriseConfig* config)
{
    for (u8 i = 0; i < config->m_fluid.m_waveCount; ++i)
    {
        if (m_sides[0].m_unk17C[i].GetSize())
            continue;
        f32 height;
        if (i == 0)
            height = config->m_fluid.m_restHeight;
        else
            height = 0.0f;
        for (Vector<FluidSide>::Iterator side = m_sides.begin(); side != m_sides.end(); ++side)
        {
            SmallVector<Vec2, 1, 5>& wave = side->m_unk17C[i];
            SmallVector<u8, 1, 5>& unk20C = side->m_unk20C;
            SmallVector<u8, 1, 5>& unk220 = side->m_unk220;
            if (wave.GetSize())
                continue;
            wave.Resize(129);
            unk20C.Resize(129);
            unk220.Resize(129);
            for (u32 j = 0; j < 129; ++j)
            {
                wave[j].m_x = 0.0f;
                wave[j].m_y = height;
                unk20C[j] = 0;
                unk220[j] = 0;
            }
            if (config->m_fluid.m_waveBlend)
            {
                side->m_unk25C = 1;
                SmallVector<Vec2, 1, 5>& shown = side->m_unk1C4[i];
                shown.Resize(129);
                for (u32 j = 0; j < 129; ++j)
                {
                    shown[j].m_x = 0.0f;
                    shown[j].m_y = height;
                }
            }
            else
                side->m_unk25C = 0;
        }
    }
}

void FluidSurface::UpdateMovers()
{
    for (u32 i = 0; i < m_movers.GetSize(); ++i)
    {
        FluidMover& mover = m_movers[i];
        Actor* actor = static_cast<Actor*>(mover.m_object.GetValid());
        if (!actor)
            continue;
        Vec2 position;
        if (mover.m_unk1C)
        {
            EventUnk522B8E1C event;
            event.m_unk4 = m_frise.GetValue();
            actor->Send(&event);
            position = event.GetPosition();
        }
        else
            position = actor->GetPosition2();
        f32 speed = Sqrt(GetSquaredLength(position - mover.m_position)) / g_engine.m_frameTime;
        mover.m_position = position;
        if (!(speed < 0.00001f) || m_unk60)
        {
            Vec2 at = position;
            u32 side, point;
            MakeWave(at, mover.m_strength, 0, side, point, speed * mover.m_scale, mover.m_radius, 1.0f, mover.m_direction);
            SendEvent(side, point, 2);
        }
    }
}

// The waves get lower at both ends, unless another side goes on there
void FluidSurface::DampEnds(FriseConfig* config)
{
    if ((config->m_fluid.m_startDamping == 0.0f && config->m_fluid.m_endDamping == 0.0f) || config->m_fluid.m_dampedLength < 0.0f)
        return;
    for (u32 i = 0; i < config->m_fluid.m_waveCount; ++i)
    {
        f32 rest;
        if (i == 0)
            rest = config->m_fluid.m_restHeight;
        else
            rest = 0.0f;
        u32 count = m_sides.size();
        FluidSide* previous = NULL;
        u32 nextIndex = 1;
        for (Vector<FluidSide>::Iterator side = m_sides.begin(); side < m_sides.end(); ++side, ++nextIndex)
        {
            FluidSide* next = NULL;
            if (nextIndex < count)
                next = &m_sides[nextIndex];
            SmallVector<Vec2, 1, 5>& wave = side->m_unk17C[i];
            if (wave.GetSize())
            {
                f32 length = Sqrt(GetSquaredLength(side->m_corners[2] - side->m_corners[0]));
                if (!(length < 0.00001f))
                {
                    u32 damped = u32(f32(side->m_unk234) * Min(config->m_fluid.m_dampedLength / length, 1.0f));
                    bbool isJoined = previous != NULL && IsNear(side->m_corners[0], previous->m_corners[2], 0.00001f);
                    if (!isJoined)
                    {
                        f32 amount = config->m_fluid.m_startDamping;
                        f32 step = amount / f32(damped + 1);
                        for (u32 j = 0; j <= damped; ++j, amount -= step)
                        {
                            Vec2* point = &wave[s32(j)];
                            point->m_y -= amount * (point->m_y - rest);
                        }
                    }
                    isJoined = next != NULL && IsNear(side->m_corners[2], next->m_corners[0], 0.00001f);
                    if (!isJoined)
                    {
                        f32 step = config->m_fluid.m_endDamping / f32(damped + 1);
                        f32 amount = 0.0f;
                        u32 pointCount = side->m_unk234;
                        for (u32 j = pointCount - damped; j <= pointCount; ++j, amount += step)
                        {
                            wave[j].m_y -= amount * (wave[j].m_y - rest);
                        }
                    }
                }
            }
            previous = &*side;
        }
    }
}

// The speed of a point depends on the one beside it, which is moved, too
static inline void MovePoint(FriseConfig* config, Vec2& point, Vec2& neighbour, f32 rest, f32 direction)
{
    point.m_x = config->m_fluid.m_waveDamping * point.m_x + (neighbour.m_y - point.m_y) + config->m_fluid.m_waveReturn * (rest - point.m_y);
    point.m_y = config->m_fluid.m_waveStep * point.m_x + point.m_y;
    neighbour.m_x = direction * (config->m_fluid.m_waveSpread * point.m_x) + neighbour.m_x;
}

// Once in each direction
void FluidSurface::MoveWaves(Frise* frise, FriseConfig* config)
{
    bbool isLoop = frise->GetPoints().IsLoop();
    for (u32 i = 0; i < config->m_fluid.m_waveCount; ++i)
    {
        f32 rest;
        if (i == 0)
            rest = config->m_fluid.m_restHeight;
        else
            rest = 0.0f;
        for (Vector<FluidSide>::Iterator side = m_sides.begin(); side < m_sides.end(); ++side)
        {
            FluidSide* next;
            if (side != m_sides.end() - 1)
                next = &*(side + 1);
            else if (isLoop)
                next = &*m_sides.begin();
            else
                next = NULL;
            if (next && !IsNear(side->m_corners[2], next->m_corners[0], 0.00001f))
                next = NULL;
            SmallVector<Vec2, 1, 5>& wave = side->m_unk17C[i];
            for (u32 j = 0; j < side->m_unk234; ++j)
                MovePoint(config, wave[j], wave[j + 1], rest, 1.0f);
            if (next)
            {
                SmallVector<Vec2, 1, 5>& nextWave = next->m_unk17C[i];
                MovePoint(config, wave[side->m_unk234], nextWave[1], rest, 1.0f);
                nextWave[0] = wave[side->m_unk234];
            }
            else
                MovePoint(config, wave[side->m_unk234], wave[side->m_unk234 - 1], rest, -1.0f);
        }
    }
    for (u32 i = 0; i < config->m_fluid.m_waveCount; ++i)
    {
        f32 rest;
        if (i == 0)
            rest = config->m_fluid.m_restHeight;
        else
            rest = 0.0f;
        s32 last = m_sides.size() - 1;
        for (s32 k = last; k >= 0; --k)
        {
            FluidSide& side = m_sides[k];
            FluidSide* previous;
            if (k > 0)
                previous = &m_sides[k - 1];
            else if (isLoop)
                previous = &m_sides[last];
            else
                previous = NULL;
            if (previous && !IsNear(side.m_corners[0], previous->m_corners[2], 0.00001f))
                previous = NULL;
            SmallVector<Vec2, 1, 5>& wave = side.m_unk17C[i];
            for (s32 j = side.m_unk234 - 1; j > 0; --j)
                MovePoint(config, wave[j], wave[j - 1], rest, 1.0f);
            if (previous)
            {
                SmallVector<Vec2, 1, 5>& previousWave = previous->m_unk17C[i];
                MovePoint(config, wave[0], previousWave[previous->m_unk234 - 1], rest, 1.0f);
                previousWave[previous->m_unk234] = wave[0];
            }
            else
                MovePoint(config, wave[0], wave[1], rest, -1.0f);
        }
    }
}

// A part of what is inlined into it stays calls
#pragma push
#pragma inline_max_total_size(1200)
inline f32 FluidSurface::GetLineHeight(FriseConfig* config, FluidSide& side, u32 index, u32 line, s32 point, u32& material)
{
    f32 result;
    if (line == 0)
        result = 0.0f;
    else
        result = 0.2f;
    u32 partCount = m_parts.size();
    const u32& path = config->m_path.GetId();
    material = reinterpret_cast<const StringId&>(path).GetValue();
    for (u8 i = 0; i < partCount; ++i)
    {
        f32 height = side.GetMovingWave(i)[point].GetY();
        u8 part = GetPart(&side, index, point);
        FluidPartConfig& partConfig = m_parts[i];
        if (part == i)
        {
            bbool isEdge = 0;
            bbool isNearEdge = 0;
            if (partConfig.m_unk54)
            {
                s32 step = config->m_fluid.m_wavePointsPerLine;
                s32 distance = (step >> 1) + partConfig.m_unk54 * step;
                if (GetPart(&side, index, point - distance) != part)
                    isNearEdge = 1;
                else if (GetPart(&side, index, point + distance) != part)
                    isNearEdge = 1;
                for (s32 offset = step - distance; offset < 0; offset += step)
                {
                    if (GetPart(&side, index, point + offset) != part)
                    {
                        isEdge = 1;
                        break;
                    }
                }
                if (!isEdge)
                {
                    for (s32 offset = step; offset <= distance - step; offset += step)
                    {
                        if (GetPart(&side, index, point + offset) != part)
                        {
                            isEdge = 1;
                            break;
                        }
                    }
                }
            }
            if (!isNearEdge && !isEdge)
            {
                if (-1000.0f != partConfig.m_unk4C)
                    height = partConfig.m_unk4C * partConfig.m_unk50;
            }
            else if (partConfig.m_hasUnk60)
                height = partConfig.m_unk60;
            if (!isEdge && height >= partConfig.m_unk0)
            {
                const StringId& own = m_parts[i].m_unk64[line];
                if (own.IsValid())
                    material = own.GetValue();
            }
        }
        else if (partConfig.m_hasUnk60)
            height = partConfig.m_unk60;
        if (line == 1)
        {
            if (partConfig.m_unk58)
            {
                if (height >= 0.0f)
                    height = -height;
                else
                    height = AbsSingle(height);
            }
            else
                height = AbsSingle(height);
        }
        result += height;
    }
    return result;
}

static inline void FinishLine(PolyLine* line)
{
    if (PolyLine* previous = line->GetConnection().m_previous)
    {
        u32 count = previous->GetPoints().GetSize();
        if (count && line->GetPoints().GetSize())
            line->SetPosition(previous->GetPoints().GetPosition(count - 1), 0);
    }
    line->SetChanged();
    line->Update();
}

// The collision lines follow the waves
void FluidSurface::MoveLines(Frise* frise, FriseConfig* config, const Vec2Triple& transform)
{
    u32 sideCount = m_sides.size();
    for (u32 i = 0; i < sideCount; ++i)
    {
        u32 lineCount = config->m_fluid.m_unk264;
        FluidSide& side = m_sides[i];
        for (u32 j = 0; j < lineCount; ++j)
        {
            FluidLine& line = side.m_lines[j];
            const Vector<PolyLine*>* lines = frise->GetLines();
            if (line.m_index < 0 || !lines)
                continue;
            PolyLine* polyLine = (*lines)[line.m_index];
            if (!polyLine)
                continue;
            Vec2 position = line.m_unk10;
            s32 step;
            bbool hasMoved = 1;
            u32 count = polyLine->GetPoints().GetSize() - 1;
            s32 point;
            u32 index;
            if (j == 1)
            {
                index = 1;
                step = -config->m_fluid.m_wavePointsPerLine;
                point = (count - 1) * config->m_fluid.m_wavePointsPerLine;
                position = line.m_unk18 - line.m_unk20 * (f32(count) - 1.0f);
            }
            else
            {
                step = config->m_fluid.m_wavePointsPerLine;
                point = 0;
                index = 0;
            }
            for (u32 k = 0; k < count; ++k, ++index)
            {
                u32 material;
                f32 height = GetLineHeight(config, side, i, j, point, material);
                Vec2 old = polyLine->GetPoints().GetPosition(index);
                Vec2 moved = transform.Transform(position + line.m_unk28 * height);
                polyLine->SetPosition(moved, index);
                if (!IsNear(old, moved, 0.001f))
                    hasMoved = 1;
                polyLine->SetMaterial(material, index);
                position += line.m_unk20;
                point += step;
            }
            u32 material;
            f32 height = GetLineHeight(config, side, i, j, side.m_unk234, material);
            if (hasMoved)
            {
                u32 moverCount = m_movers.GetSize();
                for (u32 k = 0; k < moverCount; ++k)
                {
                    BaseObject* object;
                    if (!m_movers[k].m_object.IsValid())
                        object = NULL;
                    else
                        object = static_cast<BaseObject*>(m_movers[k].m_object.GetValid());
                    if (object)
                    {
                        if (Actor* actor = DynamicCast<Actor>(object, Actor::c_id))
                        {
                            EventFluidCollisionPolylineChanged event;
                            event.m_unk4 = m_frise.GetValue();
                            actor->Send(&event);
                        }
                    }
                }
            }
            if (j == 0)
                polyLine->SetPosition(transform.Transform(line.m_unk18 + line.m_unk28 * height), count);
            else
                polyLine->SetPosition(transform.Transform(line.m_unk10 + line.m_unk28 * height), 0);
            FinishLine(polyLine);
        }
    }
}

#pragma pop
// The part at a point, which can be in another side
inline u8 FluidSurface::GetPart(const FluidSide* side, u32 index, s32 point) const
{
    while (point < 0)
    {
        if (index == 0)
            return 0;
        --index;
        side = &m_sides[index];
        point += side->m_unk234 + 1;
    }
    while (point > s32(side->m_unk234))
    {
        point -= side->m_unk234 + 1;
        ++index;
        if (index >= m_sides.size())
            return 0;
        side = &m_sides[index];
    }
    return side->m_unk220[point];
}

static inline f32 GetSimpleHeight(const FriseConfig* config, const Vector<FluidPartConfig>& parts, FluidSide& side, u32 point, u32 count, u32& material)
{
    f32 height = config->m_collision.m_height;
    for (u32 j = 0; j < count; ++j)
    {
        f32 y = side.GetWave(j)[point].m_y;
        const FluidPartConfig& part = parts[j];
        height += y;
        if (f32(side.m_unk220[point]) >= f32(j) && y >= part.m_unk0)
        {
            if (part.m_unk64[0].IsValid())
                material = part.m_unk64[0].Get();
        }
    }
    return height;
}

static inline void Choose(StringId& material, const StringId& own)
{
    if (own.IsValid())
        material = own;
}

void FluidSurface::MoveSimpleLines(Frise* frise, FriseConfig* config, const Vec2Triple& transform)
{
    const Vector<PolyLine*>* lines = frise->GetLines();
    if (!lines || !m_parts.size())
        return;
    for (Vector<FluidSide>::Iterator side = m_sides.begin(); side < m_sides.end(); ++side)
    {
        FluidLine& line = side->m_lines[0];
        if (line.m_index < 0)
            continue;
        PolyLine* polyLine = (*lines)[line.m_index];
        if (!polyLine)
            continue;
        u32 count = polyLine->GetPoints().GetSize() - 1;
        u32 point = 0;
        Vec2 low = side->m_corners[0];
        Vec2 high = side->m_corners[1];
        f32 scale = 1.0f / f32(count);
        Vec2 lowStep = (side->m_corners[2] - side->m_corners[0]) * scale;
        Vec2 highStep = (side->m_corners[3] - side->m_corners[1]) * scale;
        u32 waveCount = config->m_fluid.m_waveCount;
        for (u32 i = 0; i < count; ++i)
        {
            u32 material = config->m_path.GetId();
            f32 height = GetSimpleHeight(config, m_parts, *side, point, waveCount, material);
            polyLine->SetPosition(transform.Transform(MixPairs(low, high, height)), i);
            polyLine->SetMaterial(material, i);
            low += lowStep;
            high += highStep;
            point += config->m_fluid.m_wavePointsPerLine;
        }
        f32 height = config->m_collision.m_height;
        for (u32 j = 0; j < waveCount; ++j)
            height += side->GetWave(j)[side->m_unk234].m_y;
        Vec2 position = MixPairs(side->m_corners[2], side->m_corners[3], height);
        polyLine->SetPosition(transform.Transform(position), count);
        FinishLine(polyLine);
    }
}

void FluidSurface::MoveOutline(Frise* frise, FriseConfig* config, const Vec2Triple& transform)
{
    PointList& outline = frise->GetOutline();
    if (!outline.GetSize())
        return;
    for (Vector<FluidSide>::Iterator side = m_sides.begin(); side < m_sides.end(); ++side)
    {
        Vec2 position = side->m_outline.m_unk10;
        u32 waveCount = config->m_fluid.m_waveCount;
        for (s32 i = side->m_outline.m_first; i <= side->m_outline.m_last; ++i)
        {
            f32 height = 0.0f;
            for (u32 j = 0; j < waveCount; ++j)
                height += side->GetWave(j)[config->m_fluid.m_wavePointsPerLine * (i - side->m_outline.m_first)].m_y;
            outline.SetPosition(position + side->m_outline.m_unk28 * height, i);
            position += side->m_outline.m_unk20;
        }
    }
    frise->MoveLine(transform);
}

void FluidSurface::MoveTextures(f32 time)
{
    if (Abs(time) < 0.00001f)
        return;
    for (Vector<FluidSide>::Iterator side = m_sides.begin(); side != m_sides.end(); ++side)
    {
        if (!IsNear(side->m_unk16C, Vec2::c_zero, 0.0f))
        {
            side->m_texturePositions[0] += side->m_unk16C * time;
            side->m_texturePositions[1] += side->m_unk16C * time;
            side->m_texturePositions[2] += side->m_unk16C * time;
            side->m_texturePositions[3] += side->m_unk16C * time;
        }
    }
}

// The object of the fluid can show an effect there
void FluidSurface::SendEvent(u32 side, u32 point, s32 kind)
{
    if (!m_object || side == u32(-1) || point == u32(-1))
        return;
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FluidSide& x = m_sides[side];
    FluidLayer& layer = m_layers[side];
    Vec2 lowStart = layer.m_transform.Transform(x.m_corners[0]);
    Vec2 highStart = layer.m_transform.Transform(x.m_corners[1]);
    Vec2 lowEnd = layer.m_transform.Transform(x.m_corners[2]);
    Vec2 highEnd = layer.m_transform.Transform(x.m_corners[3]);
    f32 place = f32(point) / f32(x.m_unk234);
    Vec2 low = lowStart + (lowEnd - lowStart) * place;
    Vec2 high = highStart + (highEnd - highStart) * place;
    f32 height = layer.m_config.m_unk18 + x.GetWave(0)[point].m_y;
    Vec2 position = low + (high - low) * height;
    EventPlayFX event;
    event.SetPosition(Vec3(position, frise->GetDepth()));
    switch (kind)
    {
    case 0:
        event.SetName("onEnter");
        break;
    case 1:
        event.SetName("onLeave");
        break;
    case 2:
        event.SetName("onSwim");
        break;
    case 3:
        event.SetName("onPlouf");
        break;
    default:
        return;
    }
    static_cast<Actor*>(m_object)->Send(&event);
}

void FluidSurface::BlendWaves(FriseConfig* config)
{
    f32 blend = config->m_fluid.m_waveBlend;
    if (blend == 0.0f)
        return;
    f32 rest = 1.0f - blend;
    for (u8 i = 0; i < config->m_fluid.m_waveCount; ++i)
    {
        for (Vector<FluidSide>::Iterator side = m_sides.begin(); side != m_sides.end(); ++side)
        {
            SmallVector<Vec2, 1, 5>& wave = side->m_unk17C[i];
            SmallVector<Vec2, 1, 5>& shown = side->m_unk1C4[i];
            u32 count = side->m_unk234;
            if (wave.GetSize())
            {
                for (u32 j = 0; j <= count; ++j)
                    shown[j] = shown[j] * blend + wave[j] * rest;
            }
        }
    }
}

// Without parts and wave makers
void FluidSurface::UpdateSimple(f32 time)
{
    if (!m_sides.size())
        return;
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    Vec2Triple transform;
    transform.Set(frise->GetPosition2(), GetDirection(frise->GetAngle()), frise->GetScale(), frise->IsFlipped());
    MoveTextures(time);
    MakeWaves(config);
    UpdateMovers();
    MoveWaves(frise, config);
    BlendWaves(config);
    MoveSimpleLines(frise, config, transform);
    MoveOutline(frise, config, transform);
}

// Each side gets one layer, and others before and after it
void FluidSurface::MakeLayers(u32 after, u32 before, bbool unk)
{
    u32 count = before + after + 1;
    f32 scales[32];
    u32 index = 0;
    if (before)
    {
        f32 step = 1.0f / f32(before + 1);
        f32 scale = 1.0f - step * f32(before);
        for (; index < before; ++index, scale += step)
            scales[index] = scale;
    }
    scales[index] = 1.0f;
    ++index;
    if (after)
    {
        f32 step = 1.0f / f32(after + 1);
        f32 scale = 1.0f - step;
        for (; index < count; ++index)
        {
            scales[index] = scale;
            scale -= step;
        }
    }
    m_layers.clear();
    m_layers.Reserve(count * m_sides.size());
    u32 sideCount = m_sides.size();
    for (u32 i = 0; i < sideCount; ++i)
    {
        FluidSide& side = m_sides[i];
        for (u32 j = 0; j < count; ++j)
        {
            FluidLayer layer;
            layer.m_side = &side;
            layer.m_index = i;
            layer.m_config.m_unk0 = scales[j];
            layer.m_config.m_depth = f32(s32(j - before)) / f32(count);
            layer.m_config.m_unkC = unk;
            layer.m_parts = m_parts;
            m_layers.push_back(layer);
        }
    }
}

void FluidSurface::AddLayers(s32 direction, f32 unk1, f32 unk2, f32 unk3, f32 unk4, f32 depth)
{
    u32 sideCount = m_sides.size();
    for (u32 i = 0; i < sideCount; ++i)
    {
        FluidSide& side = m_sides[i];
        FluidLayer layer;
        layer.m_side = &side;
        layer.m_index = i;
        layer.m_config.m_depth = depth;
        layer.m_config.m_unkC = 1;
        layer.m_config.m_unk8 = direction;
        layer.m_config.m_unk10 = unk1;
        layer.m_config.m_unk14 = unk2;
        layer.m_config.m_unk18 = unk3;
        layer.m_config.m_unk1C = unk4;
        layer.m_parts = m_parts;
        m_layers.push_back(layer);
    }
}

// With the highest and lowest waves that there can be
void FluidSurface::UpdateBounds(Aabb& bounds)
{
    Frise* frise = GetFrise();
    if (!frise)
        return;
    FriseConfig* config = frise->GetConfig();
    if (!config)
        return;
    if (!m_sides.size())
        return;
    bounds.SetPoint(m_sides[0].m_corners[0]);
    for (Vector<FluidSide>::Iterator side = m_sides.begin(); side != m_sides.end(); ++side)
    {
        side->m_localBounds = Aabb(side->m_corners[0]);
        for (u32 i = 1; i < 4; ++i)
            side->m_localBounds.Add(side->m_corners[i]);
        bounds.Add(side->m_localBounds);
        Vec2 edge = side->m_corners[1] - side->m_corners[0];
        side->m_localBounds.Add(side->m_corners[0] + edge * config->m_fluid.m_lowestWave);
        side->m_localBounds.Add(side->m_corners[1] + edge * config->m_fluid.m_highestWave);
        edge = side->m_corners[3] - side->m_corners[2];
        side->m_localBounds.Add(side->m_corners[2] + edge * config->m_fluid.m_lowestWave);
        side->m_localBounds.Add(side->m_corners[3] + edge * config->m_fluid.m_highestWave);
    }
}

// It is the one that shows the effects
void FluidSurface::SpawnObject(const Path& path)
{
    Frise* frise = GetFrise();
    if (!frise || path.IsDefault())
        return;
    Scene* scene = frise->GetScene();
    SpawnInfoReference reference = SpawnInfoReference::Create();
    SpawnInfo* info = reference.Get();
    info->m_position = frise->Pickable::GetPosition();
    info->m_scene = scene ? ObjectReference(scene->GetHandle()) : ObjectReference();
    info->m_path = path;
    info->m_isLoaded = 1;
    info->m_resources = frise->GetResources();
    m_object = GetWorldManager()->Spawn(reference);
    m_unkB4 = 0;
}

void FluidSurface::AttachObject()
{
    if (m_unkB4)
        return;
    Frise* frise = GetFrise();
    if (!frise || !m_object)
        m_unkB4 = 1;
    else if (Cell* cell = m_object->GetCell())
    {
        GetWorldManager()->GetCells().Attach(cell, frise->GetCell());
        m_unkB4 = 1;
    }
}

void FluidSurface::Clear()
{
    m_sides.clear();
    m_movers.Clear();
    m_layers.clear();
    if (m_object)
    {
        m_object->Remove();
        m_object = NULL;
    }
}

void FluidPrimitive::Draw(const RenderContext& context, GfxAdapter& gfx)
{
    if (!m_patches.size() || !gfx.UnkB4(m_patches[0].m_material))
        return;
    gfx.SetParameters(&m_parameters, context);
    u32 width = 4;
    u32 height = 64;
    IndexBuffer* indices = gfx.GetGridIndices(width, height);
    VertexBuffer* vertices = gfx.GetGridVertices(width, height);
    gfx.SetIndexBuffer(indices);
    gfx.SetVertexBuffer(vertices);
    gfx.DrawFluid(m_patches, m_texture);
}

}  // namespace engine

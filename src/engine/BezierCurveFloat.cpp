#include "BezierCurveFloat.h"

#include "Engine.h"
#include "StringId.h"

// The largest function here is past the limit up to which the compiler inlines
// at every depth. The default limit is slightly too high for that
#pragma inline_max_total_size(1200)

namespace engine {

// SerializeVector as a macro. The holder has the code of it one level less deep
#define SERIALIZE_VECTOR(serializer, x, Type, flags) \
    do \
    { \
        if (serializer.IsDescribing()) \
        { \
            if (serializer.BeginType(Type::GetTypeName(), 0)) \
            { \
                Type element; \
                element.Serialize(serializer, flags); \
            } \
            serializer.DescribeArray(NULL, 1, Type::GetTypeName(), 0, 0); \
        } \
        else \
        { \
            serializer.DescribeArray(NULL, 1, Type::GetTypeName(), 0, 0); \
            if (serializer.m_reading) \
            { \
                u32 count; \
                if (serializer.ReadCount(NULL, count)) \
                { \
                    serializer.m_memory.SetVector((x), count); \
                    for (u32 i = 0; i < count; ++i) \
                    { \
                        if (serializer.BeginItem(NULL, i)) \
                        { \
                            (x)[i].Serialize(serializer, flags); \
                            serializer.EndObject(); \
                        } \
                    } \
                } \
            } \
            else \
            { \
                u32 count = (x).size(); \
                serializer.WriteCount(NULL, count); \
                if (count) \
                { \
                    serializer.m_size.Add(count * sizeof(Type), 4); \
                    for (u32 i = 0; i < count; ++i) \
                    { \
                        if (serializer.BeginItem(NULL, i)) \
                        { \
                            (x)[i].Serialize(serializer, flags); \
                            serializer.EndObject(); \
                        } \
                    } \
                } \
            } \
        } \
    } while (0)

BezierCurveFloatEmpty BezierCurveFloat::s_empty;

void KeyFloat::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void KeyFloat::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_position);
    serializer.SerializeVec2(NULL, m_in);
    serializer.SerializeVec2(NULL, m_out);
}

void BezierCurveFloat::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloat::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (!(flags & 0x40000))
    {
        if (serializer.BeginCondition(flags, 0x10000))
        {
            MakeMulti();
            BezierCurveFloatMulti* multi = DynamicCast<BezierCurveFloatMulti>(m_curve, BezierCurveFloatMulti::c_id);
            Vector<KeyFloat>& keys = multi->GetKeys();
            SERIALIZE_VECTOR(serializer, keys, KeyFloat, flags);
        }
        serializer.EndCondition();
        if (serializer.BeginCondition(flags, 0x20000))
        {
            if (flags & 0x20000 && !(serializer.m_flags & Serializer::Flag_Unk4))
                Simplify();
            SerializeObject(serializer, m_curve, &g_engine.m_unk80->m_factory, flags);
        }
        serializer.EndCondition();
        if (!(flags & 0x30000))
        {
            if (serializer.m_flags & Serializer::Flag_WriteSizes)
            {
                if (flags & 0x40 && !(serializer.m_flags & Serializer::Flag_Unk4))
                    ReplaceEmpty();
                SerializeObject(serializer, m_curve, &g_engine.m_unk80->m_factory, flags);
                if (flags & 0x40 && !(serializer.m_flags & Serializer::Flag_Unk4))
                    RestoreEmpty();
            }
            else
            {
                MakeMulti();
                BezierCurveFloatMulti* multi = DynamicCast<BezierCurveFloatMulti>(m_curve, BezierCurveFloatMulti::c_id);
                Vector<KeyFloat>& keys = multi->GetKeys();
            SERIALIZE_VECTOR(serializer, keys, KeyFloat, flags);
            }
        }
        serializer.EndCondition();
    }
    serializer.EndCondition();
}

void BezierCurveFloatInterface::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloatInterface::SerializeMembers(Serializer& serializer, u32 flags) {}

void BezierCurveFloatEmpty::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloatEmpty::SerializeMembers(Serializer& serializer, u32 flags) {}

void BezierCurveFloatConstant::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloatConstant::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_value);
}

void BezierCurveFloatLinear::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloatLinear::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_start);
    serializer.SerializeVec2(NULL, m_out);
    serializer.SerializeVec2(NULL, m_end);
    serializer.SerializeVec2(NULL, m_in);
}

void BezierCurveFloatMulti::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BezierCurveFloatMulti::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_keys, flags);
}

// The value of the curve between two keys
// The point at t of a cubic Bezier curve
static inline Vec2 GetPoint(const Vec2& start, const Vec2& out, const Vec2& in, const Vec2& end, f32 t)
{
    f32 u = 1.0f - t;
    return u * (u * u) * start + u * (3.0f * t * u) * out + u * (3.0f * t * t) * in + t * (t * t) * end;
}

static inline f32 Absf(f32 x) { return __fabsf(x); }

// The value of the curve between two keys
static f32 Interpolate(const KeyFloat& a, const KeyFloat& b, f32 time)
{
    Vec2 start = a.m_position;
    Vec2 out = a.m_out;
    Vec2 in = b.m_in;
    Vec2 end = b.m_position;
    Vec2 position;
    f32 t = (time - start.m_x) / (end.m_x - start.m_x);
    f32 low = 0.0f;
    f32 high = 1.0f;
    for (u32 i = 0; i < 20; ++i)
    {
        position = GetPoint(start, out, in, end, t);
        if (Absf(position.m_x - time) < 0.001f)
            break;
        if (position.m_x < time)
            low = t;
        else
            high = t;
        t = 0.5f * (low + high);
    }
    return position.m_y;
}

BezierCurveFloat::BezierCurveFloat() : m_curve(&s_empty) {}

// Uses a smaller class if there are few keys
void BezierCurveFloat::Simplify()
{
    if (m_curve->GetKeyCount() == 0)
    {
        BezierCurveFloatInterface* old = m_curve;
        m_curve = NULL;
        if (old != &s_empty)
            delete old;
    }
    else if (m_curve->GetKeyCount() == 1)
    {
        BezierCurveFloatInterface* old = m_curve;
        BezierCurveFloatConstant* curve =
            new (Allocate(sizeof(BezierCurveFloatConstant), MemoryId_Sequence)) BezierCurveFloatConstant;
        curve->m_value = old->GetValue(s32(0));
        m_curve = curve;
        delete old;
    }
    else if (m_curve->GetKeyCount() == 2)
    {
        BezierCurveFloatMulti* old = DynamicCast<BezierCurveFloatMulti>(m_curve, BezierCurveFloatMulti::c_id);
        BezierCurveFloatLinear* curve =
            new (Allocate(sizeof(BezierCurveFloatLinear), MemoryId_Sequence)) BezierCurveFloatLinear;
        const KeyFloat* keys = &old->GetKeys()[0];
        curve->m_start = keys[0].m_position;
        curve->m_end = keys[1].m_position;
        curve->m_out = keys[0].m_out;
        curve->m_in = keys[1].m_in;
        m_curve = curve;
        delete old;
    }
}

void BezierCurveFloat::MakeMulti()
{
    if (!m_curve || m_curve == &s_empty)
        m_curve = new (Allocate(sizeof(BezierCurveFloatMulti), MemoryId_Sequence)) BezierCurveFloatMulti;
}

void BezierCurveFloat::ReplaceEmpty()
{
    if (m_curve == &s_empty)
        m_curve = NULL;
}

void BezierCurveFloat::RestoreEmpty()
{
    if (!m_curve)
        m_curve = &s_empty;
}

BezierCurveFloatMulti::BezierCurveFloatMulti() {}

f32 BezierCurveFloatLinear::GetValue(f32 time) const
{
    if (time <= m_start.m_x)
        return m_start.m_y;
    if (time >= m_end.m_x)
        return m_end.m_y;
    KeyFloat start;
    start.m_position = m_start;
    start.m_out = m_out;
    KeyFloat end;
    end.m_position = m_end;
    end.m_in = m_in;
    return Interpolate(start, end, time);
}

f32 BezierCurveFloatMulti::GetValue(f32 time) const
{
    if (m_keys.size() == 0)
        return 0.0f;
    if (time < m_keys[0].m_position.m_x)
        return m_keys[0].m_position.m_y;
    const KeyFloat* end = m_keys.end();
    for (const KeyFloat* key = m_keys.begin(); key != end; ++key)
    {
        if (time < key->m_position.m_x)
        {
            KeyFloat a = *(key - 1);
            KeyFloat b = *key;
            return Interpolate(a, b, time);
        }
    }
    return m_keys[m_keys.size() - 1].m_position.m_y;
}

void* BezierCurveFloatMulti::Create() const
{
    return New();
}

BezierCurveFloatMulti* BezierCurveFloatMulti::New()
{
    return new (MemoryId_Serializer) BezierCurveFloatMulti;
}

}  // namespace engine

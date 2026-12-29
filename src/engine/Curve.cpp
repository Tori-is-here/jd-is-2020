#include "Curve.h"

#include "Serializer.h"

#include <stdio.h>

namespace engine {

void Curve::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Curve::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        SERIALIZE_VECTOR(serializer, m_nodes, Node, flags);
    }
    serializer.EndCondition();
}

// The names are left out of this version
const char* Curve::Node::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void Curve::Node::Serialize(Serializer& serializer, u32 flags)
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

void Curve::Node::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeVec3(NULL, m_position);
        serializer.SerializeVec3(NULL, m_in);
        serializer.SerializeVec3(NULL, m_out);
    }
    serializer.EndCondition();
}

void Curve::Update(u32 sampleCount)
{
    m_length = 0.0f;
    if (m_nodes.size() == 0)
    {
        m_segments.clear();
        return;
    }
    m_segments.resize(m_nodes.size() - 1);
    for (u32 i = 0; i < m_segments.size(); ++i)
    {
        Segment& segment = m_segments[i];
        const Node& start = m_nodes[i];
        const Node& end = m_nodes.begin()[s32(i) + 1];
        segment.m_start = m_nodes[i].m_position;
        segment.m_out = start.m_out;
        segment.m_in = end.m_in;
        segment.m_end = end.m_position;
    }
    Sample(sampleCount);
}

// Measures the curve
void Curve::Sample(u32 count)
{
    f32 distance = 0.0f;
    f32 step = 1.0f / count;
    for (u32 i = 0; i < m_segments.size(); ++i)
    {
        Segment& segment = m_segments[i];
        segment.Sample(distance, count, step);
        distance += segment.m_length;
    }
    m_length = distance;
}

inline Vec3 Curve::Segment::GetPosition(f32 t) const
{
    f32 u = 1.0f - t;
    return u * (u * u) * m_start + u * (3.0f * t * u) * m_out + u * (3.0f * t * t) * m_in + t * (t * t) * m_end;
}

void Curve::Segment::Sample(f32 distance, u32 count, f32 step)
{
    m_distance = distance;
    m_sampleCount = count;
    m_step = step;
    m_samples.resize(count);

    Vec3 last = m_start;
    f32 length = 0.0f;
    f32 t = m_step;
    for (u32 i = 0; i < m_sampleCount; ++i)
    {
        Vec3 position = GetPosition(t);
        length += (position - last).GetLength();
        last = position;
        m_samples[i] = m_distance + length;
        t += m_step;
    }
    m_length = length;
}

}  // namespace engine

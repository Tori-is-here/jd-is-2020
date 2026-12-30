#include "Vertex.h"

#include "Serializer.h"

namespace engine {

void SerializedVertex::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SerializedVertex::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec3(NULL, m_position);
    ColorInteger color = m_color;
    serializer.SerializeColorInteger(NULL, color);
    m_color = color;
    serializer.SerializeVec2(NULL, m_texturePosition);
}

void SerializedVertexIndex::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SerializedVertexIndex::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec3(NULL, m_position);
    ColorInteger color = m_color;
    serializer.SerializeColorInteger(NULL, color);
    m_color = color;
    serializer.SerializeU32(NULL, m_index);
    serializer.SerializeVec2(NULL, m_texturePosition);
}

void SerializedVertexDetail::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SerializedVertexDetail::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec3(NULL, m_position);
    ColorInteger color = m_color;
    serializer.SerializeColorInteger(NULL, color);
    m_color = color;
    serializer.SerializeVec2(NULL, m_texturePosition);
    SerializeMember(serializer, m_unk18, flags);
    SerializeMember(serializer, m_unk28, flags);
    serializer.SerializeVec2(NULL, m_unk38);
}

}  // namespace engine

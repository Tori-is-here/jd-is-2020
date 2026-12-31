#include "MusicTree.h"
#include "Serializer.h"

namespace engine {

void MusicPart_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicPart_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeU32(NULL, m_unk1C);
    serializer.SerializeU32(NULL, m_unk20);
    serializer.SerializeS32(NULL, m_unk24);
}

MusicPart_Template::MusicPart_Template() : m_unk1C(0), m_unk20(0), m_unk24(0) {}

MusicPart_Template::~MusicPart_Template() {}

}  // namespace engine

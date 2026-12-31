#include "MusicTree.h"
#include "Serializer.h"

namespace engine {

void MusicPartSet_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicPartSet_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_parts, flags);
}

MusicPartSet_Template::~MusicPartSet_Template() {}

}  // namespace engine

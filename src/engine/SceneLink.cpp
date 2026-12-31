#include "Scene.h"
#include "Serializer.h"

namespace engine {

void SceneLink::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SceneLink::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_unk8);
    serializer.SerializeObjectPath(NULL, m_unk10);
    serializer.SerializeU32(NULL, m_unk30);
    serializer.SerializeObjectPath(NULL, m_unk34);
    serializer.SerializeU32(NULL, m_unk54);
}

}  // namespace engine

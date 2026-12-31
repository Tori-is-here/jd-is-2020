#include "Engine.h"
#include "InputActionMaps.h"
#include "Serializer.h"

namespace engine {

void InputActionMap::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputActionMap::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_id);
    serializer.SerializeId(NULL, m_unkC);
    serializer.SerializeU32(NULL, m_unk8);
    serializer.SerializeId(NULL, m_unk10);
    ObjectFactory* actions = &g_engine.m_unk80->m_inputActionFactory;
    SerializeObjects(serializer, m_actions, actions, flags);
}

}  // namespace engine

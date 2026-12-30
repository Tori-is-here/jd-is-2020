#include "BrickProviderLibrary.h"
#include "Serializer.h"

namespace engine {

void EventBrickProvider::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

EventBrickProvider::EventBrickProvider(BrickProvider* user, SceneId scene, s32 channel, bbool isRemoved)
    : m_user(user), m_scene(scene), m_channel(channel), m_isRemoved(isRemoved)
{
}

u32 EventBrickProvider::GetClassId() const { return c_id; }

bbool EventBrickProvider::IsClass(u32 id) const
{
    if (id == c_id)
        return 1;
    return id == GameEvent::c_id;
}

void* EventBrickProvider::Create() const { return new (MemoryId_Serializer) EventBrickProvider; }

}  // namespace engine

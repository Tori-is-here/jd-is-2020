#include "BrickProviderLibrary.h"

namespace engine {

void BrickProviderLibrary::SetUser(SceneId scene, s32 channel, BrickProvider* user)
{
    m_users[Key(scene, channel)] = user;
    EventBrickProvider event(user, scene, channel, 0);
    Send(&event);
}

void BrickProviderLibrary::RemoveUser(SceneId scene, s32 channel)
{
    UserMap::Iterator i = m_users.Find(Key(scene, channel));
    EventBrickProvider event(i->m_second, scene, channel, 1);
    Send(&event);
    m_users.erase(i);
}

BrickProvider* BrickProviderLibrary::GetUser(SceneId scene, s32 channel)
{
    UserMap::Iterator i = m_users.Find(Key(scene, channel));
    if (i == m_users.GetEnd())
        return NULL;
    return i->m_second;
}

}  // namespace engine

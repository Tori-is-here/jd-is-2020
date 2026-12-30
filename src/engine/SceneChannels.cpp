#include "SceneChannels.h"

namespace engine {

void SceneChannels::SetUser(SceneId scene, s32 channel, SceneChannelUser* user)
{
    m_users[Key(scene, channel)] = user;
    EventSceneChannel event(user, scene, channel, 0);
    Send(&event);
}

void SceneChannels::RemoveUser(SceneId scene, s32 channel)
{
    UserMap::Iterator i = m_users.Find(Key(scene, channel));
    EventSceneChannel event(i->m_second, scene, channel, 1);
    Send(&event);
    m_users.erase(i);
}

SceneChannelUser* SceneChannels::GetUser(SceneId scene, s32 channel)
{
    UserMap::Iterator i = m_users.Find(Key(scene, channel));
    if (i == m_users.GetEnd())
        return NULL;
    return i->m_second;
}

}  // namespace engine

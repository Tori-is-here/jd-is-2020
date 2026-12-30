#ifndef ENGINE_SCENE_CHANNELS_H
#define ENGINE_SCENE_CHANNELS_H

#include "GameEvent.h"
#include "SceneChannel.h"
#include "SceneData.h"

namespace engine {

// A channel of a scene has another user. The names in this file are guesses
class EventSceneChannel : public GameEvent {
public:
    static const u32 c_id = 0x06608DE5;

    EventSceneChannel(SceneChannelUser* user, SceneId scene, u32 channel, bbool isRemoved);

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

private:
    SceneChannelUser* m_user;
    SceneId m_scene;
    u32 m_channel;
    bbool m_isRemoved;
};

// Knows which objects use the channels of the scenes
class SceneChannels : public EventSender {
public:
    void SetUser(SceneId scene, s32 channel, SceneChannelUser* user);
    void RemoveUser(SceneId scene, s32 channel);
    SceneChannelUser* GetUser(SceneId scene, s32 channel);

private:
    struct Key {
        Key(const SceneId& scene, s32 channel) : m_scene(scene), m_channel(channel) {}
        Key(const Key& x) : m_scene(x.m_scene), m_channel(x.m_channel) {}

        bbool operator<(const Key& x) const
        {
            return m_scene < x.m_scene || (!(x.m_scene < m_scene) && m_channel < x.m_channel);
        }

        SceneId m_scene;
        s32 m_channel;
    };
    typedef Map<Key, SceneChannelUser*> UserMap;

    UserMap m_users;
};

}  // namespace engine

#endif  // ENGINE_SCENE_CHANNELS_H

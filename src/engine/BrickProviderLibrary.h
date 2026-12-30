#ifndef ENGINE_BRICK_PROVIDER_LIBRARY_H
#define ENGINE_BRICK_PROVIDER_LIBRARY_H

#include "GameEvent.h"
#include "SceneChannel.h"
#include "SceneData.h"

namespace engine {

// A channel of a scene has another provider
class EventBrickProvider : public GameEvent {
public:
    static const u32 c_id = 0x06608DE5;

    EventBrickProvider() : m_user(NULL), m_scene(0), m_channel(SceneChannel_Main), m_isRemoved(1) {}
    EventBrickProvider(BrickProvider* user, SceneId scene, s32 channel, bbool isRemoved);

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    BrickProvider* GetUser() const { return m_user; }
    const SceneId& GetScene() const { return m_scene; }
    s32 GetChannel() const { return m_channel; }
    bbool IsRemoved() const { return m_isRemoved; }

private:
    BrickProvider* m_user;
    SceneId m_scene;
    s32 m_channel;
    bbool m_isRemoved;
};

// Knows which objects use the channels of the scenes
class BrickProviderLibrary : public EventSender {
public:
    BrickProviderLibrary() : EventSender("BrickProviderLibrary", 1) {}
    void SetUser(SceneId scene, s32 channel, BrickProvider* user);
    void RemoveUser(SceneId scene, s32 channel);
    BrickProvider* GetUser(SceneId scene, s32 channel);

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
    typedef Map<Key, BrickProvider*> UserMap;

    UserMap m_users;
};

}  // namespace engine

#endif  // ENGINE_BRICK_PROVIDER_LIBRARY_H

#ifndef ENGINE_PROVIDER_PLAYABLE_H
#define ENGINE_PROVIDER_PLAYABLE_H

#include "GameEvent.h"
#include "Playable.h"
#include "SceneChannel.h"

namespace engine {

// Lets the provider of a channel play a brick. The names are guesses
class ProviderPlayable : public Playable, public EventListener {
public:
    ProviderPlayable();
    virtual ~ProviderPlayable();

    void SetChannel(SceneId scene, s32 channel);

    virtual void Open(const PlayRange& range, u32 set, Brick* brick);
    virtual void Seek(Beat beat);
    virtual bbool IsSeekDone();
    virtual bbool IsReady();
    virtual void Close();
    virtual bbool IsClosed();
    virtual void Start();
    virtual void Stop();
    virtual void Update(Beat beat);
    virtual bbool IsPlaying(SceneId scene) { return scene == m_scene; }
    virtual String8 GetName() { return "Legacy"; }
    virtual String8 GetDescription(const PlayRange& range) { return "Provider bridge"; }

    virtual void ReceiveEvent(GameEvent* event);
    virtual String8 GetListenerName() { return GetName(); }

private:
    SceneId m_scene;
    s32 m_channel;
    BrickProvider* m_provider;
    u32 m_brick;
};

}  // namespace engine

#endif  // ENGINE_PROVIDER_PLAYABLE_H

#ifndef ENGINE_TAPE_LAUNCHER_CLIP_H
#define ENGINE_TAPE_LAUNCHER_CLIP_H

#include "Clip.h"
#include "StringId.h"

namespace engine {

class TapeLauncherClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0xF4A00B67;
    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<TapeLauncherClipPlayer>(); }

    TapeLauncherClipPlayer() {}
    TapeLauncherClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~TapeLauncherClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
    virtual void Start();
    virtual void OnSeek();

private:
    void Launch(s32 action);
};

// Starts or stops tapes of actors
class TapeLauncherClip : public ClipWithActor {
public:
    static const u32 c_id = 0x115F128D;

    enum Action {
        Action_Play,
        Action_Stop
    };

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TapeLauncherClip>(); }

    TapeLauncherClip() : m_action(Action_Play) {}
    virtual ~TapeLauncherClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return TapeLauncherClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 GetAction() const { return m_action; }
    const StringId& GetLabel() const { return m_label; }

private:
    u32 m_action;
    StringId m_label;
};

}  // namespace engine

#endif  // ENGINE_TAPE_LAUNCHER_CLIP_H

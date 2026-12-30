#ifndef ENGINE_ANIMATION_CLIP_H
#define ENGINE_ANIMATION_CLIP_H

#include "Clip.h"
#include "StringId.h"

namespace engine {

class AnimationClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x51D11285;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<AnimationClipPlayer>(); }

    AnimationClipPlayer() {}
    AnimationClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~AnimationClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();
};

// Plays an animation of actors. The speed is in frames for each tick
class AnimationClip : public ClipWithActor {
public:
    static const u32 c_id = 0xCBB7C029;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimationClip>(); }

    AnimationClip();
    virtual ~AnimationClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return AnimationClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const StringId& GetName() const { return m_name; }
    bbool IsLooped() const { return m_isLooped; }
    f32 GetSpeed() const { return m_speed; }
    s32 GetFirstFrame() const { return m_firstFrame; }

private:
    StringId m_name;
    bbool m_isLooped;
    f32 m_speed;
    s32 m_firstFrame;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_CLIP_H

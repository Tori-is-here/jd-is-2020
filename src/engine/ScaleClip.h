#ifndef ENGINE_SCALE_CLIP_H
#define ENGINE_SCALE_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"

namespace engine {

class SizeClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x57F8B032;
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
    virtual void* Create() const { return NewObject<SizeClipPlayer>(); }

    SizeClipPlayer() {}
    SizeClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~SizeClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();
};

class ScaleClipPlayer : public SizeClipPlayer {
public:
    static const u32 c_id = 0x77BA0589;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SizeClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<ScaleClipPlayer>(); }

    ScaleClipPlayer() NEVER_INLINE {}
    ScaleClipPlayer(Clip* clip) : SizeClipPlayer(clip) {}
    virtual ~ScaleClipPlayer() {}

    virtual u32 GetClipId() const;
};

// Sets the size of actors
class SizeClip : public ClipWithActor {
public:
    static const u32 c_id = 0x52B89D18;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<SizeClip>(); }

    SizeClip() {}
    virtual ~SizeClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return SizeClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetX() const { return m_x; }
    const BezierCurveFloat& GetY() const { return m_y; }

private:
    BezierCurveFloat m_x;
    BezierCurveFloat m_y;
};

// The same as SizeClip
class ScaleClip : public SizeClip {
public:
    static const u32 c_id = 0x5ED28F49;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return SizeClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ScaleClip>(); }

    ScaleClip() NEVER_INLINE {}
    virtual ~ScaleClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return ScaleClipPlayer::c_id; }
    virtual u32 GetTrackClassId() const { return SizeClip::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_SCALE_CLIP_H

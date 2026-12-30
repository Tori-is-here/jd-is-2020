#ifndef ENGINE_ROTATION_CLIP_H
#define ENGINE_ROTATION_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"

namespace engine {

class RotationClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x7DBE7274;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<RotationClipPlayer>(); }

    RotationClipPlayer() {}
    RotationClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~RotationClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

private:
    void SetAngles(CurveValues<3>& values);
};

// Turns actors. Only pictures and models can turn around the x and y axes
class RotationClip : public ClipWithActor {
public:
    static const u32 c_id = 0x7A9C58B3;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<RotationClip>(); }

    RotationClip();
    virtual ~RotationClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return RotationClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetX() const { return m_x; }
    const BezierCurveFloat& GetY() const { return m_y; }
    const BezierCurveFloat& GetZ() const { return m_z; }

private:
    BezierCurveFloat m_x;
    BezierCurveFloat m_y;
    BezierCurveFloat m_z;
};

}  // namespace engine

#endif  // ENGINE_ROTATION_CLIP_H

#ifndef ENGINE_PIVOT_CLIP_H
#define ENGINE_PIVOT_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"
#include "Map.h"

namespace engine {

class PivotClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0xB6CE9669;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<PivotClipPlayer>(); }

    PivotClipPlayer() {}
    PivotClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~PivotClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void Start();
    virtual void Stop();
    virtual void OnSeek();

private:
    void SetAnchor(s32 anchor, CurveValues<2>& values);

    // From before the clip was started
    Map<Actor*, u32> m_anchors;
    Map<Actor*, Vec3> m_initialPositions;
    Map<Actor*, Vec3> m_positions;
};

// Changes which part of a picture is at the actor's position
class PivotClip : public ClipWithActor {
public:
    static const u32 c_id = 0x9A19F97D;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<PivotClip>(); }

    PivotClip();
    virtual ~PivotClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return PivotClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetX() const { return m_x; }
    const BezierCurveFloat& GetY() const { return m_y; }
    u32 GetAnchor() const { return m_anchor; }

private:
    BezierCurveFloat m_x;
    BezierCurveFloat m_y;
    u32 m_anchor;
};

}  // namespace engine

#endif  // ENGINE_PIVOT_CLIP_H

#ifndef ENGINE_PROPORTION_CLIP_H
#define ENGINE_PROPORTION_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"

namespace engine {

class ProportionClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x0EC5519E;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayerWithActor::IsClass(id);
    }
    virtual void* Create() const { return NewObject<ProportionClipPlayer>(); }

    ProportionClipPlayer() {}
    ProportionClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~ProportionClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();
};

// Multiplies the size of actors
class ProportionClip : public ClipWithActor {
public:
    static const u32 c_id = 0x547775BC;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ProportionClip>(); }

    ProportionClip() {}
    virtual ~ProportionClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return ProportionClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetX() const { return m_x; }
    const BezierCurveFloat& GetY() const { return m_y; }

private:
    BezierCurveFloat m_x;
    BezierCurveFloat m_y;
};

}  // namespace engine

#endif  // ENGINE_PROPORTION_CLIP_H

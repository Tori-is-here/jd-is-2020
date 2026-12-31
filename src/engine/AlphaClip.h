#ifndef ENGINE_ALPHA_CLIP_H
#define ENGINE_ALPHA_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"

namespace engine {

class AlphaClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0xC76E5C06;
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
    virtual void* Create() const { return NewObject<AlphaClipPlayer>(); }

    AlphaClipPlayer() {}
    AlphaClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~AlphaClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

private:
    void SetAlpha(f32 alpha);
};

// Changes how transparent actors are
class AlphaClip : public ClipWithActor {
public:
    static const u32 c_id = 0x8607D582;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AlphaClip>(); }

    AlphaClip() {}
    virtual ~AlphaClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return AlphaClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetAlpha() const { return m_alpha; }

private:
    BezierCurveFloat m_alpha;
};

}  // namespace engine

#endif  // ENGINE_ALPHA_CLIP_H

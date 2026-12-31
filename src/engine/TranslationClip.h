#ifndef ENGINE_TRANSLATION_CLIP_H
#define ENGINE_TRANSLATION_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"

namespace engine {

class TranslationClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0xA5311C58;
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
    virtual void* Create() const { return NewObject<TranslationClipPlayer>(); }

    TranslationClipPlayer() {}
    TranslationClipPlayer(Clip* clip);
    virtual ~TranslationClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

private:
    void Move(CurveValues<3>& values);
};

// Moves actors
class TranslationClip : public ClipWithActor {
public:
    static const u32 c_id = 0x36A312DC;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TranslationClip>(); }

    TranslationClip() {}
    virtual ~TranslationClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return TranslationClipPlayer::c_id; }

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

#endif  // ENGINE_TRANSLATION_CLIP_H

#ifndef ENGINE_COLOR_CLIP_H
#define ENGINE_COLOR_CLIP_H

#include "BezierCurveFloat.h"
#include "Clip.h"
#include "CurveValues.h"

namespace engine {

class ColorClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x65B954F5;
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
    virtual void* Create() const { return NewObject<ColorClipPlayer>(); }

    ColorClipPlayer() {}
    ColorClipPlayer(Clip* clip);
    virtual ~ColorClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

private:
    void SetColor(CurveValues<3>& values);
};

// Changes the color of actors
class ColorClip : public ClipWithActor {
public:
    static const u32 c_id = 0xF61B3A75;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ColorClip>(); }

    ColorClip() {}
    virtual ~ColorClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return ColorClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetRed() const { return m_red; }
    const BezierCurveFloat& GetGreen() const { return m_green; }
    const BezierCurveFloat& GetBlue() const { return m_blue; }
    bbool IsEmpty() const { return m_red.IsEmpty() && m_green.IsEmpty() && m_blue.IsEmpty(); }

private:
    BezierCurveFloat m_red;
    BezierCurveFloat m_green;
    BezierCurveFloat m_blue;
};

}  // namespace engine

#endif  // ENGINE_COLOR_CLIP_H

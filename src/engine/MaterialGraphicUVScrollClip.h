#ifndef ENGINE_MATERIAL_GRAPHIC_UV_SCROLL_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_UV_SCROLL_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicUVScrollClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0x0F213D9F;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicUVScrollClipPlayer>(); }

    MaterialGraphicUVScrollClipPlayer() NEVER_INLINE {}
    MaterialGraphicUVScrollClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicUVScrollClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void Stop();
    virtual void OnSeek();

protected:
    virtual void ApplyToTransform(TextureTransform& transform, void* values);

private:
    struct Values {
        bbool m_moves;
        CurveValues<2> m_speed;
    };
};

// Changes the speed with which a texture moves
class MaterialGraphicUVScrollClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0x57E26726;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicUVScrollClip; }

    MaterialGraphicUVScrollClip() {}
    virtual ~MaterialGraphicUVScrollClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicUVScrollClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetSpeedX() const { return m_speedX; }
    const BezierCurveFloat& GetSpeedY() const { return m_speedY; }

private:
    BezierCurveFloat m_speedX;
    BezierCurveFloat m_speedY;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_UV_SCROLL_CLIP_H

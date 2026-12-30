#ifndef ENGINE_MATERIAL_GRAPHIC_UV_SCALE_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_UV_SCALE_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicUVScaleClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0xC1315CED;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicUVScaleClipPlayer>(); }

    MaterialGraphicUVScaleClipPlayer() NEVER_INLINE {}
    MaterialGraphicUVScaleClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicUVScaleClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

protected:
    virtual void ApplyToTransform(TextureTransform& transform, void* values);

private:
    struct Values {
        CurveValues<2> m_scale;
        CurveValues<2> m_center;
    };
};

// Changes the size of a texture
class MaterialGraphicUVScaleClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0x511FC7A5;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicUVScaleClip; }

    MaterialGraphicUVScaleClip() {}
    virtual ~MaterialGraphicUVScaleClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicUVScaleClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetScaleX() const { return m_scaleX; }
    const BezierCurveFloat& GetScaleY() const { return m_scaleY; }
    const BezierCurveFloat& GetCenterX() const { return m_centerX; }
    const BezierCurveFloat& GetCenterY() const { return m_centerY; }

private:
    BezierCurveFloat m_scaleX;
    BezierCurveFloat m_scaleY;
    BezierCurveFloat m_centerX;
    BezierCurveFloat m_centerY;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_UV_SCALE_CLIP_H

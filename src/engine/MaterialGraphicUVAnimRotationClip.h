#ifndef ENGINE_MATERIAL_GRAPHIC_UV_ANIM_ROTATION_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_UV_ANIM_ROTATION_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicUVAnimRotationClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0x647FE6A3;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicUVAnimRotationClipPlayer>(); }

    MaterialGraphicUVAnimRotationClipPlayer() NEVER_INLINE {}
    MaterialGraphicUVAnimRotationClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicUVAnimRotationClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void Stop();
    virtual void OnSeek();

protected:
    virtual void ApplyToTransform(TextureTransform& transform, void* values);

private:
    struct Values {
        CurveValues<1> m_angle;
        CurveValues<2> m_center;
        bbool m_rotates;
    };
};

// Changes the speed with which a texture rotates
class MaterialGraphicUVAnimRotationClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0x2E01F676;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicUVAnimRotationClip; }

    MaterialGraphicUVAnimRotationClip() {}
    virtual ~MaterialGraphicUVAnimRotationClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicUVAnimRotationClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetAngle() const { return m_angle; }
    const BezierCurveFloat& GetCenterX() const { return m_centerX; }
    const BezierCurveFloat& GetCenterY() const { return m_centerY; }

private:
    BezierCurveFloat m_angle;
    BezierCurveFloat m_centerX;
    BezierCurveFloat m_centerY;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_UV_ANIM_ROTATION_CLIP_H

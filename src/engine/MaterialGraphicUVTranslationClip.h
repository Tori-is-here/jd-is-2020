#ifndef ENGINE_MATERIAL_GRAPHIC_UV_TRANSLATION_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_UV_TRANSLATION_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicUVTranslationClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0x7BADE180;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicUVTranslationClipPlayer>(); }

    MaterialGraphicUVTranslationClipPlayer() NEVER_INLINE {}
    MaterialGraphicUVTranslationClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicUVTranslationClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

protected:
    virtual void ApplyToTransform(TextureTransform& transform, void* values);
};

// Changes the position of a texture
class MaterialGraphicUVTranslationClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0xC4115B2E;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicUVTranslationClip; }

    MaterialGraphicUVTranslationClip() {}
    virtual ~MaterialGraphicUVTranslationClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicUVTranslationClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetX() const { return m_x; }
    const BezierCurveFloat& GetY() const { return m_y; }

private:
    BezierCurveFloat m_x;
    BezierCurveFloat m_y;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_UV_TRANSLATION_CLIP_H

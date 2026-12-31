#ifndef ENGINE_MATERIAL_GRAPHIC_DIFFUSE_ALPHA_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_DIFFUSE_ALPHA_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicDiffuseAlphaClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0x57572F98;
    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicDiffuseAlphaClipPlayer>(); }

    MaterialGraphicDiffuseAlphaClipPlayer() {}
    MaterialGraphicDiffuseAlphaClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicDiffuseAlphaClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

protected:
    virtual void ApplyToLayer(TextureLayer& layer, void* values);
};

// Changes the alpha value of a layer
class MaterialGraphicDiffuseAlphaClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0xE68412CA;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicDiffuseAlphaClip; }

    MaterialGraphicDiffuseAlphaClip() {}
    virtual ~MaterialGraphicDiffuseAlphaClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicDiffuseAlphaClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetAlpha() const { return m_alpha; }

private:
    BezierCurveFloat m_alpha;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_DIFFUSE_ALPHA_CLIP_H

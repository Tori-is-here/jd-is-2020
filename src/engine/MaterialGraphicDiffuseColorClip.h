#ifndef ENGINE_MATERIAL_GRAPHIC_DIFFUSE_COLOR_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_DIFFUSE_COLOR_CLIP_H

#include "BezierCurveFloat.h"
#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicDiffuseColorClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0x5988CDD3;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicDiffuseColorClipPlayer>(); }

    MaterialGraphicDiffuseColorClipPlayer() NEVER_INLINE {}
    MaterialGraphicDiffuseColorClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicDiffuseColorClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

protected:
    virtual void ApplyToLayer(TextureLayer& layer, void* values);
};

// Changes the color of a layer
class MaterialGraphicDiffuseColorClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0xC6FED58E;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicDiffuseColorClip; }

    MaterialGraphicDiffuseColorClip() {}
    virtual ~MaterialGraphicDiffuseColorClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicDiffuseColorClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const BezierCurveFloat& GetRed() const { return m_red; }
    const BezierCurveFloat& GetGreen() const { return m_green; }
    const BezierCurveFloat& GetBlue() const { return m_blue; }

private:
    BezierCurveFloat m_red;
    BezierCurveFloat m_green;
    BezierCurveFloat m_blue;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_DIFFUSE_COLOR_CLIP_H

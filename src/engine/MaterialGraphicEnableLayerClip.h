#ifndef ENGINE_MATERIAL_GRAPHIC_ENABLE_LAYER_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_ENABLE_LAYER_CLIP_H

#include "MaterialGraphicClip.h"

namespace engine {

class MaterialGraphicEnableLayerClipPlayer : public MaterialGraphicClipPlayer {
public:
    static const u32 c_id = 0xED31628E;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return NewObject<MaterialGraphicEnableLayerClipPlayer>(); }

    MaterialGraphicEnableLayerClipPlayer() NEVER_INLINE {}
    MaterialGraphicEnableLayerClipPlayer(Clip* clip) : MaterialGraphicClipPlayer(clip) {}
    virtual ~MaterialGraphicEnableLayerClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void OnSeek();

protected:
    virtual void ApplyToLayer(TextureLayer& layer, void* values);

private:
    void Restore();
};

// Shows or hides a layer
class MaterialGraphicEnableLayerClip : public MaterialGraphicClip {
public:
    static const u32 c_id = 0x4D309320;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicClip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicEnableLayerClip; }

    MaterialGraphicEnableLayerClip();
    virtual ~MaterialGraphicEnableLayerClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return MaterialGraphicEnableLayerClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    bbool IsLayerUsed() const { return m_isLayerUsed; }

private:
    bbool m_isLayerUsed;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_ENABLE_LAYER_CLIP_H

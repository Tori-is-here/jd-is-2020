#ifndef ENGINE_MATERIAL_GRAPHIC_CLIP_H
#define ENGINE_MATERIAL_GRAPHIC_CLIP_H

#include "Clip.h"
#include "CurveValues.h"

namespace engine {

struct TextureLayer;
struct TextureTransform;

// Changes the materials of actors
class MaterialGraphicClipPlayer : public ClipPlayerWithActor {
public:
    static const u32 c_id = 0x0BE244AD;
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

    MaterialGraphicClipPlayer() {}
    MaterialGraphicClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}
    virtual ~MaterialGraphicClipPlayer() {}

protected:
    // Changes one layer, or one movement of a layer. The values are those that were
    // given to the functions below
    virtual void ApplyToLayer(TextureLayer& layer, void* values) {}
    virtual void ApplyToTransform(TextureTransform& transform, void* values) {}

    // These find what the clip changes in all of the actors
    void ApplyToLayers(void* values);
    void ApplyToTransforms(void* values);
};

// Changes something of a layer of materials
class MaterialGraphicClip : public ClipWithActor {
public:
    static const u32 c_id = 0xBB46BBAE;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipWithActor::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MaterialGraphicClip>(); }

    MaterialGraphicClip();
    virtual ~MaterialGraphicClip() {}

    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 GetLayer() const { return m_layer; }
    u32 GetTransform() const { return m_transform; }

protected:
    u32 m_layer;
    u32 m_transform;  // of the ones that the layer has
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_CLIP_H

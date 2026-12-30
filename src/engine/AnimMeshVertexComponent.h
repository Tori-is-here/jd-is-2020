#ifndef ENGINE_ANIM_MESH_VERTEX_COMPONENT_H
#define ENGINE_ANIM_MESH_VERTEX_COMPONENT_H

#include "AnimMeshVertex.h"
#include "GraphicComponent.h"
#include "TextureReference.h"

namespace engine {

class AnimMeshVertexComponent_Template;
class View;

// Shows many animations with one material
class AnimMeshVertexComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x97C46CE1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    AnimMeshVertexComponent();
    virtual ~AnimMeshVertexComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimMeshVertexComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const;
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk8C();

private:
    // Instances whose depths are almost the same
    struct Batch {
        u32 m_first;
        u32 m_count;
        f32 m_depth;
    };

    const AnimMeshVertexComponent_Template* GetTemplate() const;
    Transform2 GetTransform() const;
    Aabb GetMeshBounds() const;
    void UpdateBounds(bbool local);
    void UpdateSettings(const Vector<View*>& views) NEVER_INLINE;
    void CreateInstances(bbool replace);
    void CreateBatches(bbool single);

    Vector<AnimMeshVertexElement> m_elements;
    String8 m_unk74;
    u32 m_lastFrame;
    bbool m_canUseBatches;
    bbool m_useBatches;
    AnimMeshVertexSettings m_settings;
    Vector<Batch> m_batches;
    bbool m_followsActor;
    Vector<AnimMeshVertexInstance> m_instances;
    Aabb m_bounds;
    u32 m_material;
    f32 m_batchDepth;  // how far apart the instances of a batch can be
    bbool m_isVisible;
};

class AnimMeshVertexComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0x35E20242;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    AnimMeshVertexComponent_Template();
    virtual ~AnimMeshVertexComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimMeshVertexComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) AnimMeshVertexComponent; }
    virtual u32 GetComponentId() const { return AnimMeshVertexComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    const AnimMeshVertex* GetData() const;

    bbool m_useBatches;
    bbool m_isAnimated;
    bbool m_unk1B8;
    Path m_path;
    SerializedMaterial m_material;
    bbool m_useScale;
    TextureReference m_resource;
};

inline const AnimMeshVertexComponent_Template* AnimMeshVertexComponent::GetTemplate() const
{
    return static_cast<const AnimMeshVertexComponent_Template*>(m_template);
}

inline bbool AnimMeshVertexComponent::NeedsUpdate() const { return GetTemplate() && GetTemplate()->m_isAnimated; }

}  // namespace engine

#endif  // ENGINE_ANIM_MESH_VERTEX_COMPONENT_H

#ifndef ENGINE_MESH_3D_COMPONENT_H
#define ENGINE_MESH_3D_COMPONENT_H

#include "ActorInput.h"
#include "Animation3D.h"
#include "Animation3DTree.h"
#include "Archive.h"
#include "GraphicComponent.h"
#include "Matrix44.h"

namespace engine {

class Mesh3DComponent_Template;

// Plays the nodes of a tree
class TreePlayer {
public:
    virtual ~TreePlayer() {}
    virtual void SetNode(const StringId& name) = 0;
    virtual bbool IsNodeFinished() = 0;
    virtual bbool Unk14() = 0;
    virtual u32 GetNodeCount() = 0;
    virtual void Unk1C() = 0;
};

// A mesh whose vertices follow the nodes of a model
class SkinnedMesh : public Primitive {
public:
    SkinnedMesh() : Primitive(0) {}
    virtual ~SkinnedMesh() {}
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    Mesh m_mesh;
    Vec3 m_min;
    Vec3 m_max;
    Vector<Matrix44> m_matrices;
};

// Shows a model
class Mesh3DComponent : public GraphicComponent, public TreePlayer {
public:
    static const u32 c_id = 0x1A7E999A;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    Mesh3DComponent();
    virtual ~Mesh3DComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Mesh3DComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void Unload();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk88();
    virtual void Unk8C();
    virtual void SetNode(const StringId& name);
    virtual bbool IsNodeFinished();
    virtual bbool Unk14();
    virtual u32 GetNodeCount();
    virtual void Unk1C() {}

    // They return whether there is such a node. The matrix is relative to the
    // model, or to the world
    bbool GetLocalNodeMatrix(s32 node, Matrix44& result) const;
    bbool GetNodeMatrix(s32 node, Matrix44& result) const;
    // The same, with all of the nodes above it
    bbool GetFullNodeMatrix(s32 node, Matrix44& result) const;
    const Skeleton3D* GetSkeleton() const { return m_player.GetSkeleton(); }
    void SetTexture(u32 index, const TextureReference& x) { m_mesh.m_mesh.GetMaterial(0).SetTexture(index, x); }
    SkinnedMesh& GetFirstMesh() { return m_meshes.size() ? m_meshes[0] : m_mesh; }
    void SetRotation(f32 x, f32 y);
    void SetRotation(const Matrix44& x) { m_rotation = x; }

private:
    // Turns some nodes so that the last one gets to a place
    struct Reach {
        enum Type {
            Type_FromFirst,
            Type_FromLast,
            Type_Even,
            Type_FromLastByAngle
        };

        u32 m_unk0;
        s32 m_type;  // a Type
        s32 m_node;  // the last one
        u32 m_nodeCount;
        Matrix44 m_target;
        f32 m_maxAngle;
        s32 m_steps;
        f32 m_tolerance;
    };

    const Mesh3DComponent_Template* GetTemplate() const;
    const Matrix44& GetRotation() const { return m_rotation; }
    bbool HasMatrices() const { return m_matrices.size() && m_hasMatrices; }
    bbool HasNode(s32 node) const { return node >= 0 && node < s32(m_matrices.size()); }

    void UnloadMaterials();
    void LoadMaterials();
    void ReleaseModel();
    void LoadModel();
    void ReleaseModels();
    void LoadModels();
    void ReleaseSkeleton();
    void LoadSkeleton();
    void ReleaseAnimation();
    void LoadAnimation();
    void ReleaseAnimations();
    void LoadAnimations();
    void DrawMesh(void* views, const TextureReference& model, SkinnedMesh& mesh);
    void GetTransform(Matrix44& result) const;
    void GetInitialTransform(Matrix44& result) const;
    void CollectChain(s32 node, u32 count);
    void ApplyChain(s32 node);
    void ReachFromFirst(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance);
    void ReachFromLast(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance);
    void ReachFromLastByAngle(const Matrix44& target, f32 maxAngle, s32 steps, f32 tolerance);
    void ReachEvenly(const Matrix44& target, f32 maxAngle);
    void UpdateReaches();
    void AddModelBounds(const Texture* model, SkinnedMesh& mesh);
    void UpdateBounds();
    void SetSkeleton(const Texture* x);
    void SetAnimation(const Texture* x, f32 time);

    Vector<SerializedMaterial> m_materials;
    TextureReference m_model;
    Path m_modelPath;
    Vector<TextureReference> m_models;
    Vector<Path> m_modelPaths;
    TextureReference m_skeleton;
    Path m_skeletonPath;
    TextureReference m_animation;
    Path m_animationPath;
    Vector<Path> m_animationPaths;
    Animation3DList m_animations;
    Animation3DSet m_set;
    StringId m_defaultNode;
    Animation3DTree* m_tree;
    Vector<ActorInput> m_inputs;
    f32 m_depthScale;  // 0 for the same as the width
    Matrix44 m_transform;
    Matrix44 m_moved;  // by the animations
    Matrix44 m_initialRotation;
    Matrix44 m_rotation;
    f32 m_angleX;
    f32 m_angleY;
    SkinnedMesh m_mesh;
    Vector<SkinnedMesh> m_meshes;
    Vector<s32> m_tracks;  // that hide the meshes, or -1
    Animation3DPlayer m_player;
    bbool m_hasMatrices;
    Vector<Matrix44> m_matrices;
    f32 m_frameTime;
    bbool m_canReach;
    Vector<Matrix44> m_chain;
    Vector<f32> m_chainAngles;  // that the nodes were turned by
    Vector<Reach> m_reaches;
};

class Mesh3DComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0x68ED319A;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    Mesh3DComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Mesh3DComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) Mesh3DComponent; }
    virtual u32 GetComponentId() const { return Mesh3DComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~Mesh3DComponent_Template() {}

    Animation3DTree* CreateTree() const;
    const TextureReference& GetModel(u32 i) const { return i >= m_models.size() ? TextureReference::c_none : m_models[i]; }
    const TextureReference& GetAnimation(u32 i) const { return i >= m_animations.size() ? TextureReference::c_none : m_animations[i]; }

    Vector<SerializedMaterial> m_materials;
    TextureReference m_model;
    Path m_modelPath;
    Vector<TextureReference> m_models;
    Vector<Path> m_modelPaths;
    TextureReference m_skeleton;
    Path m_skeletonPath;
    TextureReference m_animation;
    Path m_animationPath;
    Vector<TextureReference> m_animations;
    Vector<Path> m_animationPaths;
    Animation3DSet_Template m_set;
    Animation3DTree_Template m_tree;
    Vector<ActorInput::Description> m_inputs;

private:
    // The tree, from which the ones of the actors are read
    Archive m_archive;

public:
    Color m_color;
    Aabb m_minBounds;
};

inline const Mesh3DComponent_Template* Mesh3DComponent::GetTemplate() const
{
    return static_cast<const Mesh3DComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_MESH_3D_COMPONENT_H

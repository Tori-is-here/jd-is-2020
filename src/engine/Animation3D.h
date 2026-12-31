#ifndef ENGINE_ANIMATION_3D_H
#define ENGINE_ANIMATION_3D_H

#include "Aabb.h"
#include "Matrix44.h"
#include "Mesh.h"
#include "Path.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class ActorInput;
class Animation3DTree;
class Pickable;
class ResourceSet;
class Serializer;

// The nodes of a model
class Skeleton3D {
public:
    struct Node {
        StringId m_name;
        s32 m_parent;  // -1 if there is none
        u8 m_unk8[0x44];
    };

    // -1 if there is none
    u32 FindNode(StringId name) const;
    // Where the nodes are without an animation
    void GetMatrices(Vector<Matrix44>& matrices) const;

    u32 GetNodeCount() const { return m_nodes.size(); }
    const Node& GetNode(s32 i) const { return m_nodes[i]; }

private:
    Vector<Node> m_nodes;
};

// The triangles of a model
class ModelData {
public:
    static void Clear(Mesh& mesh);
    void InitMesh(Mesh& mesh, bbool unk) const;
    void UpdateMesh(Mesh& mesh, f32 unk, const Vector<Matrix44>* matrices) const;
    void GetBounds(Box& bounds, const Matrix44& transform) const;
    const Vec3& GetMin() const;
    const Vec3& GetMax() const;
};

// How the nodes move
class Animation3D {
public:
    // Whether there is a track with this name
    bbool FindTrack(const StringId& name, s32& index) const;
};

// The materials of a component are used before those of its template
void LoadMeshMaterials(Texture* model, Mesh& mesh, const Vector<SerializedMaterial>& materials, const Vector<SerializedMaterial>& defaults);
void UnloadMeshMaterials(Texture* model, Mesh& mesh);

// An animation that can be found by its name
class Animation3DDescription {
public:
    Animation3DDescription();

private:
    Path m_path;
    StringId m_name;
    f32 m_unk1C;
    f32 m_unk20;
    bbool m_unk24;
    u32 m_unk28;
    u32 m_unk2C;
    u32 m_unk30;
    bbool m_unk34;
    TextureReference m_animation;
    f32 m_unk3C;
    f32 m_unk40;
};

class PlayedAnimation3D;

// The animations that the file of an actor lists
class Animation3DSet_Template {
public:
    Animation3DSet_Template() : m_isLoaded(0) {}

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void Load(ResourceSet* resources);

private:
    Vector<Animation3DDescription> m_animations;
    bbool m_isLoaded;
};

// Those, and the ones of one actor
class Animation3DSet {
public:
    Animation3DSet();
    ~Animation3DSet();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void Init(const Animation3DSet_Template* x);
    void AddOwn();
    bbool UpdateLoaded();
    bbool IsLoaded() const;

private:
    const Animation3DSet_Template* m_template;
    Vector<Animation3DDescription> m_own;
    Vector<PlayedAnimation3D*> m_played;
};

// The files of animations
class Animation3DList : public Vector<TextureReference> {
public:
    void Reserve(u32 count);
    void Add(const TextureReference& x);
    bbool Contains(const TextureReference& x) const;
};

// Moves the nodes of a model
class Animation3DPlayer {
public:
    // What a movement of the first node does
    enum Mode {
        Mode_Cine,               // it moves the picture
        Mode_Contracted,         // nothing
        Mode_Expanded,           // it stays where it is after the animation
        Mode_ExpandedAffectPos   // the actor moves with it
    };

    struct Visibility {
        u32 m_unk0;
        u32 m_unk4;
        bbool m_isVisible;
    };

    Animation3DPlayer();

    void SetSkeleton(Skeleton3D* x);
    void SetAnimation(Animation3D* x, const Vec3* position, f32 time);
    void SetNode(const StringId& name);
    bbool IsActive() const;
    // Returns whether the matrices were set
    bbool Update(f32 time, Vector<Matrix44>& matrices);
    // From the space of the parent of a node, and back to it
    void ToModel(Vector<Matrix44>& matrices);
    void ToParent(Vector<Matrix44>& matrices);
    void UpdateAttachments(Vector<Matrix44>& matrices);
    void SendEvents(Pickable* object);

    s32& GetMode() { return m_mode; }
    Skeleton3D* GetSkeleton() const { return m_skeleton; }
    bbool IsVisible(s32 track) const
    {
        if (track < 0 || track >= s32(m_visibilities.size()))
            return 0;
        return m_visibilities[track].m_isVisible;
    }
    void SetSources(Animation3DList* list, Animation3DSet* set, Animation3DTree* tree, Vector<ActorInput>* inputs)
    {
        m_tree = tree;
        m_list = list;
        m_set = set;
        m_inputs = inputs;
    }

    s32 m_mode;  // a Mode
    bbool m_isMoved;
    Matrix44 m_move;    // since the last frame
    Matrix44 m_offset;  // of the first node

private:
    Animation3DList* m_list;
    Animation3DSet* m_set;
    Animation3DTree* m_tree;
    Vector<ActorInput>* m_inputs;
    StringId m_node;
    Skeleton3D* m_skeleton;
    Animation3D* m_animation;
    u8 m_unkA4[0x1C];
    Vector<Vec3> m_unkC0;
    Vector<Visibility> m_visibilities;
    Vector<u32> m_unkD8;
    Vector<u32> m_unkE4;
    Vector<u32> m_unkF0;
    Vector<u32> m_unkFC;
    u8 m_unk108[0xC];
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_H

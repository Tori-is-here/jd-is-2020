#ifndef ENGINE_ANIM_MESH_VERTEX_H
#define ENGINE_ANIM_MESH_VERTEX_H

#include "Aabb.h"
#include "AnimationFile.h"
#include "Mesh.h"
#include "ObjectFactory.h"
#include "StringId.h"
#include "Transform2.h"
#include "Vector.h"

namespace engine {

// Animations whose frames are complete meshes. The names of the members are
// guesses
class AnimMeshVertex : public AnimationFile {
public:
    struct Frame;
    typedef Vector<Frame> Animation;

    AnimMeshVertex();
    virtual ~AnimMeshVertex();
    virtual void Serialize(Archive& archive, bbool isNative);
    virtual void Clear();

    u32 GetAnimationCount() const { return m_animations.size(); }
    const Animation& GetAnimation(u32 i) const { return m_animations[i]; }
    u32 GetBoundsCount() const { return m_bounds.size(); }
    const Aabb& GetBounds(u32 i) const { return m_bounds[i]; }
    // -1 if there is none with this name
    u32 FindAnimation(const StringId& name) const;

private:
    Vector<Animation> m_animations;
    Vector<u32> m_unk14;
    Vector<Aabb> m_bounds;
    u8 m_unk2C[0x44];
};

// Shows one animation at some place
struct AnimMeshVertexInstance {
    AnimMeshVertexInstance()
        : m_frame(0), m_animation(0), m_unk8(0), m_color(Color::White()), m_transform(1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f)
    {
    }

    // Starts the animation with this name, or the first one
    void SetAnimation(const AnimMeshVertex* data, const StringId& name);

    u32 m_frame;
    u32 m_animation;
    u32 m_unk8;
    Color m_color;
    Transform2 m_transform;
};

// The same in the game's data
class AnimMeshVertexElement : public FactoryObject {
public:
    static const char* GetTypeName();

    AnimMeshVertexElement()
        : m_flip(0), m_angle(0.0f), m_unkC(0), m_position(Vec3::c_zero), m_scale(Vec2::c_one), m_color(Color::White()), m_unk38(-1), m_unk3C(0)
    {
    }

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

    bbool m_flip;
    f32 m_angle;
    u32 m_unkC;
    StringId m_animation;
    Vec3 m_position;
    Vec2 m_scale;
    Color m_color;
    s32 m_unk38;
    u32 m_unk3C;
};

// How instances are drawn
struct AnimMeshVertexSettings {
    AnimMeshVertexSettings() : m_material(-1), m_depth(0.0f), m_views(0), m_unk40(1) { m_bounds.SetEmpty(); }
    AnimMeshVertexSettings(const PrimitiveParameters& parameters, u32 material, f32 depth, u32 views)
        : m_parameters(parameters), m_material(material), m_depth(depth), m_views(views), m_unk40(1)
    {
        m_bounds.SetEmpty();
    }

    PrimitiveParameters m_parameters;
    u32 m_material;  // its index in the renderer
    f32 m_depth;
    u32 m_views;  // a bit for each one that shows it
    Aabb m_bounds;
    bbool m_unk40;
};

}  // namespace engine

#endif  // ENGINE_ANIM_MESH_VERTEX_H

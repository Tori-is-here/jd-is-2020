#ifndef ENGINE_ANIMATION_MESH_H
#define ENGINE_ANIMATION_MESH_H

#include "Animation.h"
#include "Mesh.h"

namespace engine {

// A bone of an animation, at the current time
struct Bone {
    Vec2 m_position;
    u8 m_unk8[0x10];
    f32 m_length;
    u8 m_unk1C[4];
    Vec2 m_xAxis;
    f32 m_scale;  // the length of the axis
    f32 m_angle;
    u8 m_unk30[4];
    f32 m_alpha;
    f32 m_depth;
    u8 m_unk3C[4];
};

// What the picture of an animation is made from
struct AnimationMeshData {
    struct Unk58 {
        void Reset()
        {
            m_unk0 = 0;
            m_origin = Vec2::c_zero;
            m_right = Vec2::c_right;
            m_up = Vec2::c_up;
            m_unkC = 1.0f;
            m_unk4 = 1;
            m_unk8 = 0;
        }

        u32 m_unk0;
        u32 m_unk4;
        u32 m_unk8;
        f32 m_unkC;
        Vec2 m_origin;
        Vec2 m_right;
        Vec2 m_up;
    };

    // The picture changes from the old bones to the new ones
    void StartBlend(f32 x);
    void StopBlend();
    void UpdateBones();
    const Vec2* GetPolyline(StringId name, bbool unk);
    void Unk10750();
    void SetColor(Color x) { m_unkA4 = x; }

    AnimationSet* m_set;
    Vec3 m_position;
    f32 m_angle;
    Vec2 m_scale;
    Aabb m_patchBounds;
    Aabb m_bounds;
    bbool m_unk3C;
    u32 m_unk40;
    bbool m_isAsynchronous;
    bbool m_unk48;
    bbool m_isFlipped;
    s32 m_unk50;
    f32 m_unk54;
    Unk58 m_unk58;
    PrimitiveParameters m_parameters;
    Color m_unkA4;
    Vector<AnimationState> m_states;
    u8 m_unkC0[0xC];
    u32 m_blendMode;
    u32 m_unkD0;
    u32 m_format;
    u8 m_unkD8[4];
    Bone* m_bones;
    u32 m_boneCount;
    u8 m_unkE4[0x68];
    Vector<StringId> m_polylines;
    u8 m_unk158[0xAC];
    f32 m_blend;  // how much there is of the old bones
    bbool m_isHidden;
    u8 m_unk20C[0x78];
};

class AnimationMesh : public Primitive {
public:
    struct Unk50 {
        void Unk1F37B4(AnimationMesh* mesh);

        u8 m_unk0[0x3C];
    };
    struct Unk98 {
        void Unk20265C(AnimationMesh* mesh, bbool unk);

        u8 m_unk0[0x3C];
    };

    static AnimationMesh* New(u32 format, u32 blendMode, u32 unk1, u32 unk2);

    virtual ~AnimationMesh();

    u8 m_unk30[0x20];
    Unk50 m_unk50;
    Vector<f32> m_depths;
    Unk98 m_unk98;
    AnimationMeshData m_data;
};

// Draws the parts of the picture that have one depth
class AnimationMeshLayer : public Primitive {
public:
    AnimationMeshLayer(AnimationMesh* mesh, u32 index);
    virtual ~AnimationMeshLayer();
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

private:
    AnimationMesh* m_mesh;
    u32 m_index;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_MESH_H

#ifndef ENGINE_ANIM_TREE_NODE_PLAY_ANIM_PROCEDURAL_SMOOTH_H
#define ENGINE_ANIM_TREE_NODE_PLAY_ANIM_PROCEDURAL_SMOOTH_H

#include "AnimTreeNodePlayAnim.h"

namespace engine {

class AnimTreeNodePlayAnimProceduralSmooth_Template;

// Its position follows the input as if a spring pulled it
class AnimTreeNodePlayAnimProceduralSmooth : public AnimTreeNodePlayAnim {
public:
    typedef AnimTreeNodePlayAnim Super;

    static const u32 c_id = 0x6F8DC165;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayAnimProceduralSmooth() : m_velocity(0.0f), m_position(0.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodePlayAnimProceduralSmooth; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void UpdatePosition(f32 time, const Vector<ActorInput>& inputs);
    virtual ~AnimTreeNodePlayAnimProceduralSmooth() {}

private:
    const AnimTreeNodePlayAnimProceduralSmooth_Template* GetTemplate() const;

    f32 m_velocity;
    f32 m_position;
};

class AnimTreeNodePlayAnimProceduralSmooth_Template : public AnimTreeNodePlayAnim_Template {
public:
    typedef AnimTreeNodePlayAnim_Template Super;

    static const u32 c_id = 0xEEF2E99F;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayAnimProceduralSmooth_Template() : m_start(-1.0f), m_stiffness(120.0f), m_damping(10.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodePlayAnimProceduralSmooth_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodePlayAnimProceduralSmooth; }
    virtual ~AnimTreeNodePlayAnimProceduralSmooth_Template() {}

    f32 GetStart() const { return m_start; }
    f32 GetStiffness() const { return m_stiffness; }
    f32 GetDamping() const { return m_damping; }

private:
    f32 m_start;  // the first position. If it is negative, the one of the input
    f32 m_stiffness;
    f32 m_damping;
};

inline const AnimTreeNodePlayAnimProceduralSmooth_Template* AnimTreeNodePlayAnimProceduralSmooth::GetTemplate() const { return static_cast<const AnimTreeNodePlayAnimProceduralSmooth_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_PLAY_ANIM_PROCEDURAL_SMOOTH_H

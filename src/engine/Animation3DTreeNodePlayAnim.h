#ifndef ENGINE_ANIMATION_3D_TREE_NODE_PLAY_ANIM_H
#define ENGINE_ANIMATION_3D_TREE_NODE_PLAY_ANIM_H

#include "Animation3DTree.h"

namespace engine {

class Animation3DTreeNodePlayAnim_Template;

// Plays one animation
class Animation3DTreeNodePlayAnim : public BlendTreeNode<Animation3DTreeResult> {
public:
    typedef BlendTreeNode<Animation3DTreeResult> Super;

    static const u32 c_id = 0x8DFE26A9;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    Animation3DTreeNodePlayAnim() : m_animation(NULL) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Animation3DTreeNodePlayAnim; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void DestroyInBlock();
    virtual void Start(Animation3DTreeResult::Context& context);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, Animation3DTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual bbool IsValid();
    virtual void UpdatePosition(f32 time, const Vector<ActorInput>& inputs);
    virtual void UpdateSpeed(f32 time, const Vector<ActorInput>& inputs);
    virtual ~Animation3DTreeNodePlayAnim() {}

private:
    const Animation3DTreeNodePlayAnim_Template* GetTemplate() const;

    PlayedAnimation3D m_animation;
};

class Animation3DTreeNodePlayAnim_Template : public BlendTreeNodeTemplate<Animation3DTreeResult> {
public:
    typedef BlendTreeNodeTemplate<Animation3DTreeResult> Super;

    static const u32 c_id = 0x727BBB4E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    Animation3DTreeNodePlayAnim_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Animation3DTreeNodePlayAnim_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<Animation3DTreeResult>* CreateNode() const { return new (MemoryId_Thread) Animation3DTreeNodePlayAnim; }
    virtual ~Animation3DTreeNodePlayAnim_Template() {}

    const StringId& GetAnimation() const { return m_animation; }
    const InputFunction& GetPosition() const { return m_position; }
    const InputFunction& GetSpeed() const { return m_speed; }

private:
    StringId m_animation;
    InputFunction m_position;  // from 0 to 1. If it isn't used, the animation runs by itself
    InputFunction m_speed;
};

inline const Animation3DTreeNodePlayAnim_Template* Animation3DTreeNodePlayAnim::GetTemplate() const { return static_cast<const Animation3DTreeNodePlayAnim_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_TREE_NODE_PLAY_ANIM_H

#ifndef ENGINE_ANIM_TREE_NODE_BRANCH_TRANSITION_H
#define ENGINE_ANIM_TREE_NODE_BRANCH_TRANSITION_H

#include "AnimTree.h"
#include "BlendTreeNodeChooseBranch.h"

namespace engine {

// Its nodes are used one after the other, up to the last one
class AnimTreeNodeBranchTransition : public BlendTreeNodeChooseBranch<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch<AnimTreeResult> Super;

    static const u32 c_id = 0x52E3FC24;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeBranchTransition();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeBranchTransition>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Choose(const Vector<ActorInput>& inputs, bbool isInstant) {}
    virtual ~AnimTreeNodeBranchTransition() {}
};

class AnimTreeNodeBranchTransition_Template : public BlendTreeNodeChooseBranch_Template<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch_Template<AnimTreeResult> Super;

    static const u32 c_id = 0x300D6F20;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeBranchTransition_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeBranchTransition_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodeBranchTransition; }
    virtual ~AnimTreeNodeBranchTransition_Template() {}
};

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_BRANCH_TRANSITION_H

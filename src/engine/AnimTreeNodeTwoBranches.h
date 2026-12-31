#ifndef ENGINE_ANIM_TREE_NODE_TWO_BRANCHES_H
#define ENGINE_ANIM_TREE_NODE_TWO_BRANCHES_H

#include "AnimTree.h"
#include "BlendTreeNodeChooseBranch.h"

namespace engine {

class AnimTreeNodeTwoBranches_Template;

// Changes between its first two nodes. The third one is played on the way from
// the first node to the second one, and the fourth one on the way back.
// Its real name isn't known, only the ids are
class AnimTreeNodeTwoBranches : public BlendTreeNodeChooseBranch<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch<AnimTreeResult> Super;

    static const u32 c_id = 0x70658F43;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeTwoBranches();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeTwoBranches>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x);
    virtual void DestroyInBlock();
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Unk3C();
    virtual void Choose(const Vector<ActorInput>& inputs, bbool isInstant);
    virtual ~AnimTreeNodeTwoBranches() {}

private:
    enum {
        c_branchCount = 2
    };

    const AnimTreeNodeTwoBranches_Template* GetTemplate() const;

    u32 m_branch;      // the one that should be used
    u32 m_transition;  // the node that is played on the way to it, or -1
    AnimTreeResult m_transitionResult;
};

class AnimTreeNodeTwoBranches_Template : public BlendTreeNodeChooseBranch_Template<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch_Template<AnimTreeResult> Super;

    static const u32 c_id = 0x5160E0D8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeTwoBranches_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeTwoBranches_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodeTwoBranches; }
    virtual u32 GetMaxNodeCount() { return 4; }
    virtual ~AnimTreeNodeTwoBranches_Template() {}

    f32 m_returnPosition;  // before this position of a transition it can go back directly
};

inline const AnimTreeNodeTwoBranches_Template* AnimTreeNodeTwoBranches::GetTemplate() const { return static_cast<const AnimTreeNodeTwoBranches_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_TWO_BRANCHES_H

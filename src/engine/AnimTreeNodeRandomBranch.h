#ifndef ENGINE_ANIM_TREE_NODE_RANDOM_BRANCH_H
#define ENGINE_ANIM_TREE_NODE_RANDOM_BRANCH_H

#include "AnimTree.h"
#include "BlendTreeNodeChooseBranch.h"

namespace engine {

class AnimTreeNodeRandomBranch_Template;

// Uses one of its nodes by chance
class AnimTreeNodeRandomBranch : public BlendTreeNodeChooseBranch<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch<AnimTreeResult> Super;

    static const u32 c_id = 0x965C746E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeRandomBranch();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeRandomBranch>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Choose(const Vector<ActorInput>& inputs, bbool isInstant);
    virtual ~AnimTreeNodeRandomBranch() {}

private:
    const AnimTreeNodeRandomBranch_Template* GetTemplate() const;
};

class AnimTreeNodeRandomBranch_Template : public BlendTreeNodeChooseBranch_Template<AnimTreeResult> {
public:
    typedef BlendTreeNodeChooseBranch_Template<AnimTreeResult> Super;

    static const u32 c_id = 0x1C5654FE;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeRandomBranch_Template() : m_isRepeated(1) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodeRandomBranch_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodeRandomBranch; }
    virtual ~AnimTreeNodeRandomBranch_Template() {}

    bbool m_isRepeated;  // there is a new choice when a node has ended
};

inline const AnimTreeNodeRandomBranch_Template* AnimTreeNodeRandomBranch::GetTemplate() const { return static_cast<const AnimTreeNodeRandomBranch_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_RANDOM_BRANCH_H

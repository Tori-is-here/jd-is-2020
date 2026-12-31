#ifndef ENGINE_ANIM_TREE_NODE_SEQUENCE_H
#define ENGINE_ANIM_TREE_NODE_SEQUENCE_H

#include "AnimTree.h"
#include "BlendTreeNodeBlend.h"

namespace engine {

class AnimTreeNodeSequence_Template;

// Its nodes are used one after the other
class AnimTreeNodeSequence : public BlendTreeNodeBlend<AnimTreeResult> {
public:
    typedef BlendTreeNodeBlend<AnimTreeResult> Super;

    static const u32 c_id = 0x0753142E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeSequence() : m_index(-1), m_loops(0), m_loop(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodeSequence; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Unk3C();
    virtual ~AnimTreeNodeSequence() {}

private:
    const AnimTreeNodeSequence_Template* GetTemplate() const;
    void SetNode(const Vector<ActorInput>& inputs, u32 index);

    u32 m_index;
    s32 m_loops;
    s32 m_loop;
};

class AnimTreeNodeSequence_Template : public BlendTreeNodeBlend_Template<AnimTreeResult> {
public:
    typedef BlendTreeNodeBlend_Template<AnimTreeResult> Super;

    static const u32 c_id = 0x355CE175;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodeSequence_Template() : m_loops(0), m_isRandom(0), m_maxLoops(0), m_minLoops(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodeSequence_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodeSequence; }
    virtual ~AnimTreeNodeSequence_Template() {}

    s32 m_loops;  // -1 is without an end
    bbool m_isRandom;
    u32 m_maxLoops;
    u32 m_minLoops;
};

inline const AnimTreeNodeSequence_Template* AnimTreeNodeSequence::GetTemplate() const { return static_cast<const AnimTreeNodeSequence_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_SEQUENCE_H

#ifndef ENGINE_ANIMATION_3D_TREE_NODE_SEQUENCE_H
#define ENGINE_ANIMATION_3D_TREE_NODE_SEQUENCE_H

#include "Animation3DTree.h"
#include "BlendTreeNodeBlend.h"

namespace engine {

class Animation3DTreeNodeSequence_Template;

// Its nodes are used one after the other
class Animation3DTreeNodeSequence : public BlendTreeNodeBlend<Animation3DTreeResult> {
public:
    typedef BlendTreeNodeBlend<Animation3DTreeResult> Super;

    static const u32 c_id = 0xCFF65BA8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    Animation3DTreeNodeSequence() : m_index(-1), m_loops(0), m_loop(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Animation3DTreeNodeSequence; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<Animation3DTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, Animation3DTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Unk3C();
    virtual ~Animation3DTreeNodeSequence() {}

private:
    const Animation3DTreeNodeSequence_Template* GetTemplate() const;
    void SetNode(const Vector<ActorInput>& inputs, u32 index);

    u32 m_index;
    s32 m_loops;
    s32 m_loop;
};

class Animation3DTreeNodeSequence_Template : public BlendTreeNodeBlend_Template<Animation3DTreeResult> {
public:
    typedef BlendTreeNodeBlend_Template<Animation3DTreeResult> Super;

    static const u32 c_id = 0x5EEF6D2C;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    Animation3DTreeNodeSequence_Template() : m_loops(0), m_isRandom(0), m_maxLoops(0), m_minLoops(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Animation3DTreeNodeSequence_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<Animation3DTreeResult>* CreateNode() const { return new (MemoryId_Thread) Animation3DTreeNodeSequence; }
    virtual ~Animation3DTreeNodeSequence_Template() {}

    s32 m_loops;  // -1 is without an end
    bbool m_isRandom;
    u32 m_maxLoops;
    u32 m_minLoops;
};

inline const Animation3DTreeNodeSequence_Template* Animation3DTreeNodeSequence::GetTemplate() const { return static_cast<const Animation3DTreeNodeSequence_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_TREE_NODE_SEQUENCE_H

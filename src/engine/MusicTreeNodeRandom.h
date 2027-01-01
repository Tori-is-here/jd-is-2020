#ifndef ENGINE_MUSIC_TREE_NODE_RANDOM_H
#define ENGINE_MUSIC_TREE_NODE_RANDOM_H

#include "MusicTreeNode.h"

namespace engine {

class MusicTreeNodeRandom_Template;

// Chooses the next node by chance
class MusicTreeNodeRandom : public MusicTreeNode {
public:
    typedef MusicTreeNode Super;

    static const u32 c_id = 0xBB78D467;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeRandom() : m_index(-1), m_isStarted(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeNodeRandom>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void DestroyInBlock();
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Unk3C();
    virtual ~MusicTreeNodeRandom() {}

private:
    const MusicTreeNodeRandom_Template* GetTemplate() const;
    void SetNode(const Vector<ActorInput>& inputs, u32 index);
    void FillRemaining();

    u32 m_index;
    bbool m_isStarted;
    Vector<u32> m_remaining;  // the nodes that can be chosen
    MusicTreeResult m_result;
};

class MusicTreeNodeRandom_Template : public MusicTreeNode_Template {
public:
    typedef MusicTreeNode_Template Super;

    static const u32 c_id = 0x4A769E62;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeRandom_Template() : m_isLooped(1), m_first(-1), m_unk58(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNodeRandom_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeNodeRandom; }
    virtual ~MusicTreeNodeRandom_Template() {}

    bbool m_isLooped;
    u32 m_first;  // is played only once. -1 is without one
    u32 m_unk58;
};

inline const MusicTreeNodeRandom_Template* MusicTreeNodeRandom::GetTemplate() const { return static_cast<const MusicTreeNodeRandom_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_NODE_RANDOM_H

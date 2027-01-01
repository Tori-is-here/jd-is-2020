#ifndef ENGINE_MUSIC_TREE_NODE_SEQUENCE_H
#define ENGINE_MUSIC_TREE_NODE_SEQUENCE_H

#include "MusicTreeNode.h"

namespace engine {

class MusicTreeNodeSequence_Template;

// Plays its nodes one after the other
class MusicTreeNodeSequence : public MusicTreeNode {
public:
    typedef MusicTreeNode Super;

    static const u32 c_id = 0xBDDE5D01;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeSequence() : m_index(-1), m_isStarted(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeNodeSequence>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void DestroyInBlock();
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Unk3C();
    virtual ~MusicTreeNodeSequence() {}

private:
    const MusicTreeNodeSequence_Template* GetTemplate() const;
    void SetNode(const Vector<ActorInput>& inputs, u32 index);

    u32 m_index;
    MusicTreeResult m_result;
    bbool m_isStarted;
};

class MusicTreeNodeSequence_Template : public MusicTreeNode_Template {
public:
    typedef MusicTreeNode_Template Super;

    static const u32 c_id = 0xA7DEF63F;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeSequence_Template() : m_first(-1), m_isFirstPlayedOnce(0), m_isLooped(0), m_unk5C(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNodeSequence_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeNodeSequence; }
    virtual ~MusicTreeNodeSequence_Template() {}

    u32 m_first;
    bbool m_isFirstPlayedOnce;  // a loop doesn't play the first node again
    bbool m_isLooped;
    u32 m_unk5C;
};

inline const MusicTreeNodeSequence_Template* MusicTreeNodeSequence::GetTemplate() const { return static_cast<const MusicTreeNodeSequence_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_NODE_SEQUENCE_H

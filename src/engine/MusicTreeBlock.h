#ifndef ENGINE_MUSIC_TREE_BLOCK_H
#define ENGINE_MUSIC_TREE_BLOCK_H

#include "MusicTreeNode.h"

namespace engine {

class MusicTreeBlock_Template;

// Plays some parts of the music. The classes under it choose which one is next
class MusicTreeBlock : public MusicTreeNode {
public:
    typedef MusicTreeNode Super;

    static const u32 c_id = 0xE24EBF49;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeBlock();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeBlock>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual bbool IsValid();
    // Starts to count again
    virtual void Reset();
    virtual ~MusicTreeBlock() {}

    const MusicTreeBlock_Template* GetTemplate() const;

protected:
    u32 GetFirst();
    u32 GetRandomPart();

    bbool m_isKept;
    u32 m_count;  // the parts that it has played
    u32 m_first;
    Vector<u32> m_remaining;  // the parts that can be chosen by chance
};

class MusicTreeBlock_Template : public MusicTreeNode_Template {
public:
    typedef MusicTreeNode_Template Super;

    static const u32 c_id = 0x9AB69974;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeBlock_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeBlock_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeBlock; }
    virtual ~MusicTreeBlock_Template() {}

    enum {
        First_None = -1,
        First_Random = 0x80000001,
        First_Next = 0x80000002,
        First_Unk3 = 0x80000003
    };

    u32 GetFirst() const { return m_first; }
    StringId GetPart(u32 i) const
    {
        if (i < m_parts.size())
            return m_parts[i];
        return StringId::c_invalid;
    }

    bbool m_isPlayedOnce;  // a list of blocks removes it when it has ended
    u32 m_count;
    u32 m_first;  // a part, or one of First_*
    Vector<StringId> m_parts;
    bbool m_isContinued;  // doesn't begin again with the first part
};

inline const MusicTreeBlock_Template* MusicTreeBlock::GetTemplate() const { return static_cast<const MusicTreeBlock_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_BLOCK_H

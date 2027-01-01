#ifndef ENGINE_MUSIC_TREE_NODE_BLOCKS_H
#define ENGINE_MUSIC_TREE_NODE_BLOCKS_H

#include "BlendTreeNodeBlend.h"
#include "MusicTree.h"

namespace engine {

class MusicTreeNodeBlocks_Template;

// Plays blocks one after the other. The name is a guess
class MusicTreeNodeBlocks : public BlendTreeNodeBlend<MusicTreeResult> {
public:
    typedef BlendTreeNodeBlend<MusicTreeResult> Super;

    static const u32 c_id = 0x92E8BB21;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeBlocks();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeNodeBlocks>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void DestroyInBlock();
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual bbool IsValid();
    virtual ~MusicTreeNodeBlocks() {}

private:
    const MusicTreeNodeBlocks_Template* GetTemplate() const;
    void SetBlock(const Vector<ActorInput>& inputs, u32 index);

    u32 m_index;
    Vector<BlendTreeNode<MusicTreeResult>*> m_blocks;  // those that can still be played
    MusicTreeResult m_result;
};

class MusicTreeNodeBlocks_Template : public BlendTreeNodeBlend_Template<MusicTreeResult> {
public:
    typedef BlendTreeNodeBlend_Template<MusicTreeResult> Super;

    static const u32 c_id = 0x0D375BB7;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNodeBlocks_Template();
    virtual ~MusicTreeNodeBlocks_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeNodeBlocks_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeNodeBlocks; }

    u32 m_unk4C;
    bbool m_isLooped;
};

inline const MusicTreeNodeBlocks_Template* MusicTreeNodeBlocks::GetTemplate() const { return static_cast<const MusicTreeNodeBlocks_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_NODE_BLOCKS_H

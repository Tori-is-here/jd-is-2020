#ifndef ENGINE_MUSIC_TREE_NODE_H
#define ENGINE_MUSIC_TREE_NODE_H

#include "BlendTreeNodeBlend.h"
#include "MusicTree.h"

namespace engine {

class MusicTreeNode_Template;

// The base of the nodes that choose music
class MusicTreeNode : public BlendTreeNodeBlend<MusicTreeResult> {
public:
    typedef BlendTreeNodeBlend<MusicTreeResult> Super;

    static const u32 c_id = 0x7B7FC5BA;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNode; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool IsValid();
};

class MusicTreeNode_Template : public BlendTreeNodeBlend_Template<MusicTreeResult> {
public:
    typedef BlendTreeNodeBlend_Template<MusicTreeResult> Super;

    static const u32 c_id = 0xFE2667F1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeNode_Template() : m_unk4C(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNode_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeNode; }

    u32 m_unk4C;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_NODE_H

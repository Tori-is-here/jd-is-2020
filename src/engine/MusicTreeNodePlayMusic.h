#ifndef ENGINE_MUSIC_TREE_NODE_PLAY_MUSIC_H
#define ENGINE_MUSIC_TREE_NODE_PLAY_MUSIC_H

#include "MusicTreeNode.h"

namespace engine {

class MusicTreeNodePlayMusic_Template;

// Plays one part
class MusicTreeNodePlayMusic : public MusicTreeNode {
public:
    typedef MusicTreeNode Super;

    static const u32 c_id = 0x44124AFE;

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
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNodePlayMusic; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual bbool IsValid() { return 1; }
    virtual ~MusicTreeNodePlayMusic() {}

private:
    const MusicTreeNodePlayMusic_Template* GetTemplate() const;
};

class MusicTreeNodePlayMusic_Template : public MusicTreeNode_Template {
public:
    typedef MusicTreeNode_Template Super;

    static const u32 c_id = 0x6818BD48;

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
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeNodePlayMusic_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeNodePlayMusic; }
    virtual ~MusicTreeNodePlayMusic_Template() {}

    StringId m_part;
};

inline const MusicTreeNodePlayMusic_Template* MusicTreeNodePlayMusic::GetTemplate() const { return static_cast<const MusicTreeNodePlayMusic_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_NODE_PLAY_MUSIC_H

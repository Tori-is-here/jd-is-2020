#ifndef ENGINE_MUSIC_TREE_BLOCK_SEQUENCE_H
#define ENGINE_MUSIC_TREE_BLOCK_SEQUENCE_H

#include "MusicTreeBlock.h"

namespace engine {

class MusicTreeBlockSequence_Template;

// Plays the parts in their order
class MusicTreeBlockSequence : public MusicTreeBlock {
public:
    typedef MusicTreeBlock Super;

    static const u32 c_id = 0x693B49A3;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeBlockSequence();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeBlockSequence; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Reset();
    virtual ~MusicTreeBlockSequence() {}

private:
    u32 m_part;
};

class MusicTreeBlockSequence_Template : public MusicTreeBlock_Template {
public:
    typedef MusicTreeBlock_Template Super;

    static const u32 c_id = 0x27DFBD99;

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
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeBlockSequence_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeBlockSequence; }
    virtual ~MusicTreeBlockSequence_Template() {}
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_BLOCK_SEQUENCE_H

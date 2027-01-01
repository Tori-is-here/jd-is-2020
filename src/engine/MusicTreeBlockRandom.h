#ifndef ENGINE_MUSIC_TREE_BLOCK_RANDOM_H
#define ENGINE_MUSIC_TREE_BLOCK_RANDOM_H

#include "MusicTreeBlock.h"

namespace engine {

class MusicTreeBlockRandom_Template;

// Chooses the next part by chance
class MusicTreeBlockRandom : public MusicTreeBlock {
public:
    typedef MusicTreeBlock Super;

    static const u32 c_id = 0xEBF8CDA9;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    MusicTreeBlockRandom();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicTreeBlockRandom>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void Reset();
    virtual ~MusicTreeBlockRandom() {}

private:
    u32 GetRandomPart();

    u32 m_part;
    Vector<u32> m_remaining;
};

class MusicTreeBlockRandom_Template : public MusicTreeBlock_Template {
public:
    typedef MusicTreeBlock_Template Super;

    static const u32 c_id = 0x02C4D1C6;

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
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTreeBlockRandom_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<MusicTreeResult>* CreateNode() const { return new (MemoryId_Thread) MusicTreeBlockRandom; }
    virtual ~MusicTreeBlockRandom_Template() {}
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TREE_BLOCK_RANDOM_H

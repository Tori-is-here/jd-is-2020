#ifndef ENGINE_ANIM_TREE_H
#define ENGINE_ANIM_TREE_H

#include "Animation.h"
#include "BlendTree.h"

namespace engine {

// The animations that the nodes of a tree play, and how much there is of each
class AnimTreeResult : public BlendTreeResult<AnimTreeResult> {
public:
    // What the nodes need to find their animations
    struct Context {
        Context(AnimationSet& set) : m_set(&set) {}

        AnimationSet* m_set;
    };

    struct Entry {
        Entry() : m_animation(NULL), m_weight(1.0f), m_unk1C(0), m_sendsEvents(0) {}

        PlayedAnimation* m_animation;
        AnimationEvents m_events;
        f32 m_weight;
        bbool m_unk1C;
        bbool m_sendsEvents;
    };

    AnimTreeResult() : m_position(0.0f), m_isFinished(0), m_isLooped(0) {}

    virtual ~AnimTreeResult() {}
    virtual void Append(AnimTreeResult& x, f32 weight, bbool isMain, bbool isLargest);
    virtual void Add(const AnimTreeResult& x);
    virtual void Free()
    {
        BlendTreeResult<AnimTreeResult>::Free();
        m_entries.Release();
    }
    virtual void Clear()
    {
        BlendTreeResult<AnimTreeResult>::Clear();
        m_entries.clear();
        m_isFinished = 0;
        m_isLooped = 0;
        m_position = 0.0f;
    }

    u32 GetCount() const { return m_entries.size(); }
    const Entry& operator[](u32 i) const { return m_entries[i]; }

    Vector<Entry> m_entries;
    f32 m_position;  // from 0 to 1
    bbool m_isFinished;
    bbool m_isLooped;
};

class AnimTree : public BlendTree<AnimTreeResult> {
public:
    typedef BlendTree<AnimTreeResult> Super;

    AnimTree() {}
    virtual ~AnimTree() {}

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, AnimTreeResult& result);
};

class AnimTree_Template : public BlendTreeTemplate<AnimTreeResult> {
public:
    typedef BlendTreeTemplate<AnimTreeResult> Super;

    static const u32 c_id = 0x6A25A2FB;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == Super::c_id;
    }

    AnimTree_Template();

    static const char* GetTypeName();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return NewObject<AnimTree_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_H

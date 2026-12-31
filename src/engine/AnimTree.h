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
        PlayedAnimation* m_animation;
        AnimationEvents m_events;
        f32 m_weight;
        bbool m_unk1C;
        bbool m_sendsEvents;
    };

    AnimTreeResult() : m_unk1C(0.0f), m_isFinished(0), m_isLooped(0) {}

    virtual ~AnimTreeResult() {}
    virtual void Append(AnimTreeResult& x, f32 weight, bbool isMain);
    virtual void Add(const AnimTreeResult& x);
    virtual void Free();
    virtual void Clear()
    {
        BlendTreeResult<AnimTreeResult>::Clear();
        m_entries.clear();
        m_isFinished = 0;
        m_isLooped = 0;
        m_unk1C = 0.0f;
    }

    u32 GetCount() const { return m_entries.size(); }
    const Entry& operator[](u32 i) const { return m_entries[i]; }

    Vector<Entry> m_entries;
    f32 m_unk1C;
    bbool m_isFinished;
    bbool m_isLooped;
};

class AnimTree_Template : public BlendTreeTemplate<AnimTreeResult> {
public:
    static const u32 c_id = 0x6A25A2FB;

    AnimTree_Template();

    static const char* GetTypeName();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

class AnimTree : public BlendTree<AnimTreeResult> {
public:
    AnimTree() {}
    virtual ~AnimTree() {}

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, AnimTreeResult& result);
};

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_H

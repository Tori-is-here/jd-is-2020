#ifndef ENGINE_ANIMATION_TREE_H
#define ENGINE_ANIMATION_TREE_H

#include "Animation.h"
#include "BlendTree.h"

namespace engine {

// The animations that the nodes of a tree play, and how much there is of each
class AnimationTreeResult : public BlendTreeResult<AnimationTreeResult> {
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

    AnimationTreeResult() : m_unk1C(0.0f), m_isFinished(0), m_isLooped(0) {}

    virtual ~AnimationTreeResult() {}
    virtual void Append(AnimationTreeResult& x, f32 weight, bbool isMain);
    virtual void Add(const AnimationTreeResult& x);
    virtual void Free();
    virtual void Clear()
    {
        BlendTreeResult<AnimationTreeResult>::Clear();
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

class AnimationTree_Template : public BlendTreeTemplate<AnimationTreeResult> {
public:
    static const u32 c_id = 0x6A25A2FB;

    AnimationTree_Template();

    static const char* GetTypeName();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

class AnimationTree : public BlendTree<AnimationTreeResult> {
public:
    AnimationTree() {}
    virtual ~AnimationTree() {}

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, AnimationTreeResult& result);
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_TREE_H

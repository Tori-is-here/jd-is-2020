#ifndef ENGINE_ANIMATION_3D_TREE_H
#define ENGINE_ANIMATION_3D_TREE_H

#include "Animation3D.h"
#include "BlendTree.h"

namespace engine {

// The same as AnimationTreeResult, for models
class Animation3DTreeResult : public BlendTreeResult<Animation3DTreeResult> {
public:
    struct Context {
        Context(Animation3DSet& set) : m_set(&set) {}

        Animation3DSet* m_set;
    };

    struct Event {
        u32 m_unk0;
        u32 m_unk4;
        u32 m_unk8;

        ~Event() {}
    };

    struct Entry {
        PlayedAnimation3D* m_animation;
        f32 m_unk4;
        f32 m_weight;
        u32 m_unkC;
        Vector<Event> m_events;
        u32 m_unk1C;
    };

    Animation3DTreeResult() : m_unk1C(0.0f), m_isFinished(0), m_unk24(0) {}

    virtual ~Animation3DTreeResult() {}
    virtual void Append(const Animation3DTreeResult& x);
    virtual void Add(const Animation3DTreeResult& x);
    virtual void Clear()
    {
        BlendTreeResult<Animation3DTreeResult>::Clear();
        m_entries.clear();
        m_isFinished = 0;
        m_unk24 = 0;
        m_unk1C = 0.0f;
    }

    Vector<Entry> m_entries;
    f32 m_unk1C;
    bbool m_isFinished;
    u32 m_unk24;
};

class Animation3DTree_Template : public BlendTreeTemplate<Animation3DTreeResult> {
public:
    Animation3DTree_Template();

    static const char* GetTypeName();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

class Animation3DTree : public BlendTree<Animation3DTreeResult> {
public:
    Animation3DTree() : m_unkD0(0) {}
    virtual ~Animation3DTree() {}

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, Animation3DTreeResult& result);

private:
    u32 m_unkD0;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_TREE_H

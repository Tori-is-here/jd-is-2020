#ifndef ENGINE_ANIMATION_3D_TREE_H
#define ENGINE_ANIMATION_3D_TREE_H

#include "Animation3D.h"
#include "BlendTree.h"

namespace engine {

// An animation of the result of a tree
struct Animation3DTreeResultEntry {
    Animation3DTrack* m_track;
    f32 m_time;
    f32 m_weight;
    bbool m_isMoved;
    Vector<Animation3D::TrackState> m_states;
    const Vector<Animation3D::TrackState>* m_last;  // from the frame before
};

// The same as AnimationTreeResult, for models
class Animation3DTreeResult : public BlendTreeResult<Animation3DTreeResult> {
public:
    struct Context {
        Context(Animation3DSet& set) : m_set(&set) {}

        Animation3DSet* m_set;
    };

    typedef Animation3DTreeResultEntry Entry;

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

    void SetUnkD0(bbool x) { m_unkD0 = x; }
    // The same as GetBlend, but 0 if there is none
    u32 GetBlendFrames() const
    {
        u32 blend = m_blend;
        if (blend == -1)
            blend = 0;
        return blend;
    }

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, Animation3DTreeResult& result);

private:
    u32 m_unkD0;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_TREE_H

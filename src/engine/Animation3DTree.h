#ifndef ENGINE_ANIMATION_3D_TREE_H
#define ENGINE_ANIMATION_3D_TREE_H

#include "Animation3D.h"
#include "BlendTree.h"

namespace engine {

// An animation of the result of a tree
struct Animation3DTreeResultEntry {
    Animation3DTreeResultEntry() : m_track(NULL), m_time(0.0f), m_weight(1.0f), m_isMoved(0), m_last(NULL) {}

    Animation3DTrack* m_track;
    f32 m_time;
    f32 m_weight;
    bbool m_isMoved;
    Vector<Animation3D::TrackState> m_states;
    const Vector<Animation3D::TrackState>* m_last;  // from the frame before
};

// The same as AnimTreeResult, for models
class Animation3DTreeResult : public BlendTreeResult<Animation3DTreeResult> {
public:
    struct Context {
        Context(Animation3DSet& set) : m_set(&set) {}

        Animation3DSet* m_set;
    };

    typedef Animation3DTreeResultEntry Entry;

    Animation3DTreeResult() : m_position(0.0f), m_isFinished(0), m_isLooped(0) {}

    virtual ~Animation3DTreeResult() {}
    virtual void Append(Animation3DTreeResult& x, f32 weight, bbool isMain, bbool isLargest);
    virtual void Add(const Animation3DTreeResult& x);
    virtual void Clear()
    {
        BlendTreeResult<Animation3DTreeResult>::Clear();
        m_entries.clear();
        m_isFinished = 0;
        m_isLooped = 0;
        m_position = 0.0f;
    }

    Vector<Entry> m_entries;
    f32 m_position;  // from 0 to 1
    bbool m_isFinished;
    bbool m_isLooped;
};

class Animation3DTree : public BlendTree<Animation3DTreeResult> {
public:
    typedef BlendTree<Animation3DTreeResult> Super;

    Animation3DTree() : m_endsTransition(0) {}
    virtual ~Animation3DTree() {}

    // At the next update
    void EndTransition(bbool x) { m_endsTransition = x; }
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
    bbool m_endsTransition;
};

class Animation3DTree_Template : public BlendTreeTemplate<Animation3DTreeResult> {
public:
    typedef BlendTreeTemplate<Animation3DTreeResult> Super;

    static const u32 c_id = 0x297C5EC3;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == Super::c_id;
    }

    Animation3DTree_Template();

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
    virtual void* Create() const { return NewObject<Animation3DTree_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_3D_TREE_H

#ifndef ENGINE_ANIM_TREE_NODE_PLAY_ON_OFF_H
#define ENGINE_ANIM_TREE_NODE_PLAY_ON_OFF_H

#include "AnimTreeNodePlayAnim.h"

namespace engine {

class AnimTreeNodePlayOnOff_Template;

// Uses one node while its criteria are met and another one while they aren't.
// Between them it plays an animation, which goes back if they change again
class AnimTreeNodePlayOnOff : public BlendTreeNode<AnimTreeResult> {
public:
    typedef BlendTreeNode<AnimTreeResult> Super;

    static const u32 c_id = 0x2F6D97A7;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayOnOff();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodePlayOnOff>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ~AnimTreeNodePlayOnOff();
    virtual void Build(const BlendTreeNodeTemplate<AnimTreeResult>* x);
    virtual void Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x);
    virtual void DestroyInBlock();
    virtual void Start(AnimTreeResult::Context& context);
    virtual void Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const;
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);

private:
    enum State {
        State_On,
        State_Off,
        State_ToOn,
        State_ToOff
    };

    const AnimTreeNodePlayOnOff_Template* GetTemplate() const;
    // Starts or turns the animation when the criteria have changed
    void UpdateState(const Vector<ActorInput>& inputs);
    void UpdateNodes(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    // On or off
    State GetWantedState(const Vector<ActorInput>& inputs) const;

    BlendTreeNode<AnimTreeResult>* m_on;
    BlendTreeNode<AnimTreeResult>* m_off;
    AnimTreeNodePlayAnim m_toOn;
    AnimTreeNodePlayAnim m_toOff;
    Vector<InputCriterion> m_criteria;
    AnimTreeResult m_result;
    State m_state;
    bbool m_inBlock;
};

class AnimTreeNodePlayOnOff_Template : public BlendTreeNodeTemplate<AnimTreeResult> {
public:
    typedef BlendTreeNodeTemplate<AnimTreeResult> Super;

    static const u32 c_id = 0x3AAD7849;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayOnOff_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodePlayOnOff_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodePlayOnOff; }
    virtual ~AnimTreeNodePlayOnOff_Template();
    virtual void Unload();

    BlendTreeNodeTemplate<AnimTreeResult>* m_on;
    BlendTreeNodeTemplate<AnimTreeResult>* m_off;
    AnimTreeNodePlayAnim_Template m_toOn;
    AnimTreeNodePlayAnim_Template m_toOff;
    Vector<InputCriterionTemplate> m_criteria;
};

inline const AnimTreeNodePlayOnOff_Template* AnimTreeNodePlayOnOff::GetTemplate() const { return static_cast<const AnimTreeNodePlayOnOff_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_PLAY_ON_OFF_H

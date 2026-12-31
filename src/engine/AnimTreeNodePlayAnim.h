#ifndef ENGINE_ANIM_TREE_NODE_PLAY_ANIM_H
#define ENGINE_ANIM_TREE_NODE_PLAY_ANIM_H

#include "AnimTree.h"

namespace engine {

class AnimTreeNodePlayAnim_Template;

// Plays one animation
class AnimTreeNodePlayAnim : public BlendTreeNode<AnimTreeResult> {
public:
    typedef BlendTreeNode<AnimTreeResult> Super;

    static const u32 c_id = 0x596FBA3C;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    static const char* GetTypeName();

    AnimTreeNodePlayAnim() : m_isFirst(1) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodePlayAnim; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Start(AnimTreeResult::Context& context);
    virtual void MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual bbool IsValid();
    virtual void UpdatePosition(f32 time, const Vector<ActorInput>& inputs);
    virtual void UpdateSpeed(f32 time, const Vector<ActorInput>& inputs);
    virtual ~AnimTreeNodePlayAnim() {}

    void SetReversed(bbool x);
    bbool IsReversed() const;

protected:
    const AnimTreeNodePlayAnim_Template* GetTemplate() const;

    PlayedAnimation m_animation;
    bbool m_isFirst;  // the animation doesn't move in this frame
};

class AnimTreeNodePlayAnim_Template : public BlendTreeNodeTemplate<AnimTreeResult> {
public:
    typedef BlendTreeNodeTemplate<AnimTreeResult> Super;

    static const u32 c_id = 0xEA217003;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    static const char* GetTypeName();

    AnimTreeNodePlayAnim_Template() : m_unk78(1), m_sendsEvents(1) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodePlayAnim_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodePlayAnim; }
    virtual ~AnimTreeNodePlayAnim_Template() {}

    const StringId& GetAnimation() const { return m_animation; }
    const InputFunction& GetPosition() const { return m_position; }
    const InputFunction& GetSpeed() const { return m_speed; }
    bbool GetUnk78() const { return m_unk78; }
    bbool SendsEvents() const { return m_sendsEvents; }

private:
    StringId m_animation;
    InputFunction m_position;  // from 0 to 1. If it isn't used, the animation runs by itself
    InputFunction m_speed;
    bbool m_unk78;
    bbool m_sendsEvents;
};

inline const AnimTreeNodePlayAnim_Template* AnimTreeNodePlayAnim::GetTemplate() const { return static_cast<const AnimTreeNodePlayAnim_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_PLAY_ANIM_H

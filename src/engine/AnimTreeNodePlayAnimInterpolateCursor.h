#ifndef ENGINE_ANIM_TREE_NODE_PLAY_ANIM_INTERPOLATE_CURSOR_H
#define ENGINE_ANIM_TREE_NODE_PLAY_ANIM_INTERPOLATE_CURSOR_H

#include "AnimTreeNodePlayAnim.h"

namespace engine {

class AnimTreeNodePlayAnimInterpolateCursor_Template;

// Its input always sets the position. At the beginning it is reached slowly
class AnimTreeNodePlayAnimInterpolateCursor : public AnimTreeNodePlayAnim {
public:
    typedef AnimTreeNodePlayAnim Super;

    static const u32 c_id = 0x1F19AF55;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayAnimInterpolateCursor() : m_time(0.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimTreeNodePlayAnimInterpolateCursor; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x);
    virtual void Begin(const Vector<ActorInput>& inputs);
    virtual void UpdatePosition(f32 time, const Vector<ActorInput>& inputs);
    virtual ~AnimTreeNodePlayAnimInterpolateCursor() {}

private:
    const AnimTreeNodePlayAnimInterpolateCursor_Template* GetTemplate() const;

    f32 m_time;  // since the beginning
};

class AnimTreeNodePlayAnimInterpolateCursor_Template : public AnimTreeNodePlayAnim_Template {
public:
    typedef AnimTreeNodePlayAnim_Template Super;

    static const u32 c_id = 0x93FBE508;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    AnimTreeNodePlayAnimInterpolateCursor_Template() : m_duration(0.2f), m_start(0.5f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AnimTreeNodePlayAnimInterpolateCursor_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual BlendTreeNode<AnimTreeResult>* CreateNode() const { return new (MemoryId_Thread) AnimTreeNodePlayAnimInterpolateCursor; }
    virtual ~AnimTreeNodePlayAnimInterpolateCursor_Template() {}

    f32 GetDuration() const { return m_duration; }
    f32 GetStart() const { return m_start; }

private:
    f32 m_duration;  // until the position of the input is reached
    f32 m_start;     // the first position
};

inline const AnimTreeNodePlayAnimInterpolateCursor_Template* AnimTreeNodePlayAnimInterpolateCursor::GetTemplate() const { return static_cast<const AnimTreeNodePlayAnimInterpolateCursor_Template*>(m_template); }

}  // namespace engine

#endif  // ENGINE_ANIM_TREE_NODE_PLAY_ANIM_INTERPOLATE_CURSOR_H

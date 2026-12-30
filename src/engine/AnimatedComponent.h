#ifndef ENGINE_ANIMATED_COMPONENT_H
#define ENGINE_ANIMATED_COMPONENT_H

#include "ActorInput.h"
#include "AnimLightComponent.h"
#include "AnimationTree.h"
#include "Archive.h"

namespace engine {

class AnimatedComponent_Template;

// Shows animations that are chosen and mixed by a tree
class AnimatedComponent : public AnimLightComponent {
public:
    static const u32 c_id = 0x62A12110;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return AnimLightComponent::IsClassId(id);
    }

    AnimatedComponent();
    virtual ~AnimatedComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimatedComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk8C();
    virtual void Unk94(bbool& x);
    virtual void UpdateAnimations(f32 time);
    virtual bbool UpdateBlend();
    virtual bbool OnBonesUpdated();
    virtual bbool NeedsBonesNow() const { return NeedsBonesAtOnce() || m_followsBone; }
    virtual void SetNext(const StringId& name, u32 blend);
    virtual void PlayDefault();
    virtual void Restart();
    virtual bbool IsFinished()
    {
        return !m_tree->IsChanging() && (m_tree->GetNodeCount() ? m_tree->IsNodeFinished() : IsAnyFinished()) && !m_nextNode.IsValid();
    }
    virtual void ApplyNext();

private:
    // Something that is told before the picture changes
    class Unk2CC {
    public:
        virtual void Unk08() = 0;
        virtual void Unk0C() = 0;
    };

    struct Unk2D0 {
        Vec3 m_unk0;
        u32 m_unkC;
        Vec2 m_unk10;
    };

    enum {
        c_unk2D0Count = 4
    };

    const AnimatedComponent_Template* GetTemplate() const;

    void SetInput(StringId name, f32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_float = value;
                break;
            }
        }
    }
    void SetInput(StringId name, u32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_uint = value;
                break;
            }
        }
    }

    // At the depth of the actor. It doesn't change if there is no such bone
    void GetBonePlace(Vec3& position) const;
    void FollowBone();
    void GetNames(const AnimationTreeResult& result, SmallVector<StringId, 1, 5>& names);

    SmallVector<StringId, 1, 5> m_oldNames;
    SmallVector<StringId, 1, 5> m_newNames;
    Unk2CC* m_unk2CC;
    Vector<Unk2D0> m_unk2D0;
    AnimationTree* m_tree;
    StringId m_nextNode;
    StringId m_node;
    u32 m_bone;  // the one that stays at its place
    Unk2D0 m_unk2EC;
    bbool m_followsBone;
    Vec3 m_bonePosition;
    Vec3 m_target;
    f32 m_followTime;
    f32 m_followDuration;
    bbool m_isFollowStarted;
    Vector<ActorInput> m_inputs;
    bbool m_unk338;
};

class AnimatedComponent_Template : public AnimLightComponent_Template {
public:
    static const u32 c_id = 0x9E401F14;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return AnimLightComponent_Template::IsClassId(id);
    }

    AnimatedComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimatedComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) AnimatedComponent; }
    virtual u32 GetComponentId() const { return AnimatedComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~AnimatedComponent_Template() {}

    AnimationTree* CreateTree() const;

    Vector<ActorInput::Description> m_inputs;
    AnimationTree_Template m_tree;

private:
    // The tree, from which the ones of the actors are read
    Archive m_archive;
};

inline const AnimatedComponent_Template* AnimatedComponent::GetTemplate() const
{
    return static_cast<const AnimatedComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_ANIMATED_COMPONENT_H

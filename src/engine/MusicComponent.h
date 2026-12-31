#ifndef ENGINE_MUSIC_COMPONENT_H
#define ENGINE_MUSIC_COMPONENT_H

#include "ActorComponent.h"
#include "ActorInput.h"
#include "MusicTree.h"

namespace engine {

class MusicComponent_Template;

// Plays the music of a scene, which goes on if the next scene has the same
class MusicComponent : public ActorComponent {
public:
    static const u32 c_id = 0x9EE709E0;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    MusicComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Unk64();
    virtual void Unk68();
    virtual void Unk8C();
    virtual void Unk94(bbool& x);

private:
    static MusicComponent* s_active;

    const MusicComponent_Template* GetTemplate() const;

    bbool m_isNew;  // the music wasn't there before
};

class MusicComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0xEE6355D8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    MusicComponent_Template();
    virtual ~MusicComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<MusicComponent_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) MusicComponent; }
    virtual u32 GetComponentId() const { return MusicComponent::c_id; }

    const Vector<ActorInput::Description>& GetInputs() const { return m_inputs; }
    const Vector<MusicPart_Template>& GetParts() const { return m_parts.m_parts; }
    const MusicTree_Template& GetTree() const { return m_tree; }

private:
    Vector<ActorInput::Description> m_inputs;
    MusicPartSet_Template m_parts;
    MusicTree_Template m_tree;
};

inline const MusicComponent_Template* MusicComponent::GetTemplate() const
{
    return static_cast<const MusicComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_MUSIC_COMPONENT_H

#ifndef ENGINE_SOUND_COMPONENT_H
#define ENGINE_SOUND_COMPONENT_H

#include "ActorComponent.h"
#include "SoundDescriptor.h"
#include "TextureReference.h"

namespace engine {

class SoundComponent_Template;

// Plays a sound where the actor is
class SoundComponent : public ActorComponent {
public:
    static const u32 c_id = 0x7DD8643C;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    SoundComponent();
    virtual ~SoundComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) SoundComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual bbool Unk3C();
    virtual void Update(f32 time);
    virtual void Unk88();

    // The sound that a file has
    TextureReference GetResource(u32 i) const;
    SoundHandle Play(u32 unk, const SoundStart* start);
    void Stop(SoundHandle& sound, bbool unk) const;
    void Stop(bbool unk);
    bbool IsPlaying(const SoundHandle& sound) const;
    const SoundDescriptor_Template* GetDescriptor() const;
    u32 GetResourceCount() const;
    SoundSequence* GetSequence() { return &m_sequence; }

private:
    const SoundComponent_Template* GetTemplate() const
    {
        return reinterpret_cast<const SoundComponent_Template*>(m_template);
    }
    void SerializeSounds(Serializer& serializer, u32 flags);
    void Cancel();

    SoundHandle m_sound;
    SoundSequence m_sequence;
};

class SoundComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0xD94D6C53;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    static SoundComponent_Template* New() NEVER_INLINE;

    SoundComponent_Template();
    virtual ~SoundComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void SetInBlock();
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) SoundComponent; }
    virtual u32 GetComponentId() const { return SoundComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    const SoundDescriptor_Template* GetDescriptor() const { return &m_descriptor; }
    u32 GetResourceCount() const { return m_resources.size(); }
    TextureReference GetResource(u32 i) const
    {
        if (i >= m_resources.size())
            return TextureReference::c_none;
        return m_resources[i];
    }

private:
    void SerializeSounds(Serializer& serializer, u32 flags);

    SoundDescriptor_Template m_descriptor;
    Vector<TextureReference> m_resources;  // for each path
};

inline SoundComponent_Template* SoundComponent_Template::New() { return new (MemoryId_Serializer) SoundComponent_Template; }

}  // namespace engine

#endif  // ENGINE_SOUND_COMPONENT_H

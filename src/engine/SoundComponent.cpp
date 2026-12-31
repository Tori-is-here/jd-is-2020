#include "SoundComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "ResourceKey.h"
#include "ResourceSet.h"
#include "Serializer.h"
#include "Texture.h"

namespace engine {

void SoundComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeSounds(serializer, flags);
}

// It is saved as a list, but there is always one
void SoundComponent_Template::SerializeSounds(Serializer& serializer, u32 flags)
{
    if (serializer.m_reading)
    {
        Vector<SoundDescriptor_Template> sounds;
        SerializeVector(serializer, sounds, flags);
        if (sounds.size() == 1)
            CopyObject(sounds[0], m_descriptor);
    }
    else
    {
        Vector<SoundDescriptor_Template> sounds;
        sounds.push_back(m_descriptor);
        SerializeVector(serializer, sounds, flags);
    }
}

SoundComponent_Template::SoundComponent_Template() {}

SoundComponent_Template::~SoundComponent_Template() {}

bbool SoundComponent_Template::Load(bbool unk)
{
    m_descriptor.Load();
    Vector<Path> paths(m_descriptor.GetPaths());
    ResourceType type = m_descriptor.m_isStream ? ResourceType_SoundStream : ResourceType_Sound;
    for (u32 i = 0; i < paths.size(); ++i)
    {
        ResourceSet* resources = m_actorTemplate->GetResourceSet();
        TextureReference resource = resources->Load(type, ResourceKey(paths[i]));
        if (resource.Get())
        {
            if (m_descriptor.m_isStream)
                resource.Get()->SetUnk5C(m_descriptor.m_unkC8);
            m_resources.push_back(resource);
        }
    }
    return 1;
}

void SoundComponent_Template::Unload(bbool unk)
{
    m_descriptor.Unload();
    for (u32 i = 0; i < m_resources.size(); ++i)
    {
        TextureReference resource = m_resources[i];
        m_actorTemplate->GetResourceSet()->Remove(resource);
    }
    m_resources.Release();
}

void SoundComponent_Template::SetInBlock()
{
    ActorComponentTemplate::SetInBlock();
    m_descriptor.SetInBlock();
}

void SoundComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeSounds(serializer, flags);
}

// The component had its own sounds before. They aren't used anymore
void SoundComponent::SerializeSounds(Serializer& serializer, u32 flags)
{
    if (serializer.m_reading)
    {
        Vector<SoundDescriptor_Template> sounds;
        SerializeVector(serializer, sounds, flags);
        if (sounds.size())
        {
            for (u32 i = 0; i < sounds.size(); ++i)
                Vector<Path> paths(sounds[i].GetPaths());
        }
    }
    else
    {
        Vector<SoundDescriptor_Template> sounds;
        SerializeVector(serializer, sounds, flags);
    }
}

SoundComponent::SoundComponent() : m_sound(SoundHandle()) { m_sequence.SetComponent(this); }

inline void SoundComponent::Cancel()
{
    if (m_sound.IsValid())
        GetSound()->Cancel(m_sound);
}

SoundComponent::~SoundComponent() { Cancel(); }

TextureReference SoundComponent::GetResource(u32 i) const { return GetTemplate()->GetResource(i); }

void SoundComponent::Unk88() { Cancel(); }

bbool SoundComponent::Unk3C() { return m_sound.IsValid() && GetSound()->IsPlaying(m_sound); }

void SoundComponent::Update(f32 time)
{
    bbool isStopped = !GetSound()->IsPlaying(m_sound);
    if (isStopped)
    {
        bbool isEnded = !GetSound()->IsPaused(m_sound);
        if (isEnded)
            m_sound = SoundHandle();
    }
}

SoundHandle SoundComponent::Play(u32 unk, const SoundStart* start)
{
    if (m_sound.IsValid())
        Stop(0);
    if (m_actor->IsRemoving())
        return SoundHandle();
    if (!GetSound()->m_isReady)
        return SoundHandle();
    if (!GetTemplate()->GetDescriptor())
        return SoundHandle();
    u32 count = GetDescriptor()->m_paths.size();
    if (GetDescriptor()->m_params.m_playMode == SoundParams::PlayMode_Sequence)
        m_sequence.Restart();
    if (!count)
        return SoundHandle();
    TextureReference resource = GetTemplate()->GetResource(m_sequence.GetNext());
    if (!resource.Get())
        return SoundHandle();
    SoundHandle sound;
    if (GetDescriptor()->m_isStream)
    {
        if (!resource.Get())
            return SoundHandle();
        sound = GetSound()->PlayStream(resource.Get(), m_actor->GetHandle(), this, unk);
    }
    else
    {
        if (!resource.Get())
            return SoundHandle();
        sound = GetSound()->Play(resource.Get(), m_actor->GetHandle(), this, unk, start ? start->m_offset : 0.0f);
    }
    if (sound.IsValid())
    {
        if (View::s_views[0][0] && View::s_views[0][0]->GetCamera())
            GetSound()->SetPosition(sound, View::s_views[0][0]->GetCamera()->GetPosition());
        if (start)
            GetSound()->Start(sound, *start);
        else
            GetSound()->Start(sound);
        m_sound = sound;
        return sound;
    }
    if (GetDescriptor()->m_unkB4 == SoundDescriptor_Template::UnkB4_Unk3)
    {
        m_sound = GetSound()->Find(GetDescriptor());
        return m_sound;
    }
    return SoundHandle();
}

void SoundComponent::Stop(SoundHandle& sound, bbool unk) const
{
    if (sound.IsValid())
    {
        bbool stops = !unk || (unk && GetSound()->GetUnkA4(sound));
        if (stops)
        {
            GetSound()->Stop(sound);
            sound.Clear();
        }
    }
}

void SoundComponent::Stop(bbool unk) { Stop(m_sound, unk); }

bbool SoundComponent::IsPlaying(const SoundHandle& sound) const
{
    if (sound.IsValid())
        return GetSound()->IsPlaying(sound);
    return 0;
}

const SoundDescriptor_Template* SoundComponent::GetDescriptor() const { return GetTemplate()->GetDescriptor(); }

u32 SoundComponent::GetResourceCount() const { return GetTemplate()->GetResourceCount(); }

}  // namespace engine

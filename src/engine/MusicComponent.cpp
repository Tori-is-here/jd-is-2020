#include "MusicComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "Serializer.h"

namespace engine {

MusicComponent* MusicComponent::s_active;

void MusicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_parts, flags);
    SerializeMember(serializer, m_tree, flags);
    SerializeVector(serializer, m_inputs, flags);
}

MusicComponent_Template::MusicComponent_Template() {}

MusicComponent_Template::~MusicComponent_Template() {}

void MusicComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicComponent::MusicComponent() : m_isNew(0) {}

void MusicComponent::Start()
{
    Music* music = GetSound()->GetMusic(GetTemplate()->GetTree().m_music);
    if (music && music->GetTree() != &GetTemplate()->GetTree())
    {
        GetSound()->RemoveMusic(music);
        music->Release();
        delete music;
        music = NULL;
    }
    if (!music)
    {
        m_isNew = 1;
        music = new (MemoryId_Sound) Music;
        music->Init(m_actor, GetTemplate());
        GetSound()->AddMusic(music);
    }
}

void MusicComponent::Unk8C()
{
    if (m_isNew)
    {
        Music* music = GetSound()->GetMusic(GetTemplate()->GetTree().m_music);
        if (music)
        {
            music->Start();
            m_isNew = 0;
        }
    }
}

void MusicComponent::Unk64()
{
    if (!s_active)
        s_active = this;
}

void MusicComponent::Unk68()
{
    if (s_active == this)
        s_active = NULL;
}

void MusicComponent::Unk94(bbool& x)
{
    ActorComponent::Unk94(x);
    GetSound()->GetMusic(GetTemplate()->GetTree().m_music);
}

void MusicComponent::Load(u32 mode)
{
    if (s32(mode) == 3)
    {
        Music* music = GetSound()->GetMusic(GetTemplate()->GetTree().m_music);
        if (music)
        {
            GetSound()->RemoveMusic(music);
            music->Release();
            delete music;
        }
    }
}

}  // namespace engine

#include "SoundInstances.h"
#include "StreamInstance.h"

// Otherwise the insertion into the map is inlined completely
#pragma inline_max_total_size(450)

#include "Engine.h"
#include "SoundCategories.h"
#include "SoundComponent.h"
#include "Texture.h"

namespace engine {

SoundInstances::SoundInstances(u32 voiceCount) : m_voiceCount(voiceCount)
{
    m_free.Reserve(m_voiceCount);
    for (u32 i = 0; i < m_voiceCount; ++i)
        m_free.push_back(new (MemoryId_Sound) VoiceInstance);
}

SoundInstances::~SoundInstances()
{
    while (!m_instances.IsEmpty())
        Remove(m_instances.GetBegin());
    Sleep(20);
    for (u32 i = 0; i < m_free.size(); ++i)
        delete m_free[i];
    m_free.clear();
    while (m_closing.size())
    {
        Update(0.0f);
        Sleep(20);
    }
}

void SoundInstances::Cancel(const SoundHandle& handle)
{
    Instances::Iterator i = m_instances.Find(handle);
    if (i != m_instances.GetEnd())
    {
        if (!i->m_second->GetDescriptor() || !i->m_second->GetDescriptor()->m_unkCC)
            Remove(i);
        else
            i->m_second->m_sequence = NULL;
    }
}

void SoundInstances::Remove(Instances::Iterator i)
{
    Instances::Iterator last = i;
    SoundInstance* instance = last->m_second;
    m_instances.erase(last);
    instance->StopNow();
    GetSound()->RemoveInstance(instance);
    instance->Close();
    if (instance->IsTemporary())
    {
        instance->Update(0.0f);
        if (instance->IsFree())
            delete instance;
        else
            m_closing.push_back(instance);
    }
    else
    {
        static_cast<VoiceInstance*>(instance)->m_isUsed = 0;
        m_free.push_back(static_cast<VoiceInstance*>(instance));
    }
}

void SoundInstances::Remove(SoundInstance* x)
{
    SoundHandle handle = x->m_handle;
    Instances::Iterator i = m_instances.Find(handle);
    if (i != m_instances.GetEnd())
    {
        m_instances.erase(i);
        if (x->IsTemporary())
        {
            x->Update(0.0f);
            if (x->IsFree())
                delete x;
            else
                m_closing.push_back(x);
        }
        else
        {
            static_cast<VoiceInstance*>(x)->m_isUsed = 0;
            m_free.push_back(static_cast<VoiceInstance*>(x));
        }
    }
}

void SoundInstances::Clear()
{
    while (!m_instances.IsEmpty())
        Remove(m_instances.GetBegin());
}

SoundHandle SoundInstances::Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 offset)
{
    if (resource->IsLoaded())
    {
        SoundInstance* instance = TakeVoice(0);
        if (instance)
        {
            if (GetSound()->AddToCategories(instance, actor, component->GetDescriptor()))
            {
                bbool loops = component->GetDescriptor()->m_params.m_loops != 0;
                if (component->GetDescriptor()->m_params.m_playMode == SoundParams::PlayMode_Sequence)
                {
                    instance->m_isSequence = 1;
                    loops = 0;
                }
                VoiceParams params(0, loops, resource->IsUnk5DD2EC(), offset);
                if (instance->Open(resource->GetData(), params))
                {
                    instance->Init(actor, component, unk);
                    instance->SetResource(TextureReference(resource));
                    GetSound()->AddInstance(instance);
                    return instance->m_handle;
                }
                instance->RemoveFromCategories();
            }
            Remove(instance);
        }
    }
    return SoundHandle();
}

SoundHandle SoundInstances::PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk)
{
    if (resource->IsLoaded())
    {
        StreamInstance* instance;
        if (component->GetDescriptor()->m_params.m_unk0 == 2)
            instance = MakeMusic();
        else
            instance = MakeStream();
        if (instance)
        {
            instance->m_unkA8 = component->GetDescriptor()->m_params.m_unk0;
            if (GetSound()->AddToCategories(instance, actor, component->GetDescriptor()))
            {
                bbool loops = component->GetDescriptor()->m_params.m_loops != 0;
                if (component->GetDescriptor()->m_params.m_playMode == SoundParams::PlayMode_Sequence)
                {
                    instance->m_isSequence = 1;
                    loops = 0;
                }
                VoiceParams params(0, loops, 0, 0.0f);
                if (instance->Open(resource->GetModelData(), params))
                {
                    instance->m_stream = static_cast<StreamResource*>(static_cast<Resource*>(resource));
                    instance->Init(actor, component, unk);
                    instance->SetResource(TextureReference(resource));
                    GetSound()->AddInstance(instance);
                    return instance->m_handle;
                }
                instance->RemoveFromCategories();
            }
            Remove(instance);
        }
    }
    return SoundHandle();
}

void SoundInstances::Update(f32 seconds)
{
    Instances::Iterator i = m_instances.GetBegin();
    while (i != m_instances.GetEnd())
    {
        SoundInstance* instance = i->m_second;
        Instances::Iterator done = m_instances.GetEnd();
        if (instance)
        {
            instance->Update(seconds);
            if (!instance->IsPlaying() && (!instance->m_isSequence || instance->m_state == BaseSoundInstance::State_Stopped))
                done = i;
        }
        ++i;
        if (done != m_instances.GetEnd())
            Remove(done);
    }
    for (u32 i = 0; i < m_closing.size(); ++i)
    {
        SoundInstance* instance = m_closing[i];
        instance->Update(0.0f);
        if (instance->IsFree())
        {
            delete instance;
            m_closing.erase(m_closing.begin() + i);
        }
    }
}

SoundInstance* SoundInstances::TakeVoice(u32 unk)
{
    VoiceInstance* instance = NULL;
    for (u32 i = 0; i < m_free.size(); ++i)
    {
        if (m_free[i]->IsFree() && !m_free[i]->m_isUsed)
        {
            instance = m_free[i];
            instance->m_isUsed = 1;
            m_free.erase(m_free.begin() + i);
            break;
        }
    }
    if (instance)
    {
        SoundHandle handle = SoundHandle::GetNew();
        instance->m_handle = handle;
        instance->m_state = BaseSoundInstance::State_Ready;
        m_instances.GetShared(handle) = instance;
        return instance;
    }
    return NULL;
}

StreamInstance* SoundInstances::MakeMusic()
{
    StreamInstance* instance = new StreamInstance(2);
    SoundHandle handle = SoundHandle::GetNew();
    instance->m_handle = handle;
    instance->m_state = BaseSoundInstance::State_Ready;
    m_instances.GetShared(handle) = instance;
    return instance;
}

StreamInstance* SoundInstances::MakeStream()
{
    StreamInstance* instance = new StreamInstance(1);
    SoundHandle handle = SoundHandle::GetNew();
    instance->m_handle = handle;
    instance->m_state = BaseSoundInstance::State_Ready;
    m_instances.GetShared(handle) = instance;
    return instance;
}

SoundInstance* SoundInstances::Find(const SoundHandle& handle)
{
    Instances::Iterator i = m_instances.Find(handle);
    if (i != m_instances.GetEnd())
        return i->m_second;
    return NULL;
}

}  // namespace engine

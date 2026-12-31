#include "MusicManager.h"
#include "Engine.h"

namespace engine {

MusicManager::MusicManager()
{
    g_engine.m_events->AddListener(EventSetUintInput::c_id, this);
    g_engine.m_events->AddListener(EventPlayMusic::c_id, this);
    g_engine.m_events->AddListener(EventStopMusic::c_id, this);
    for (u32 i = 0; i < c_count; ++i)
    {
        m_musics[i] = NULL;
        m_waiting[i].Reset();
    }
}

MusicManager::~MusicManager()
{
    m_templates.Clear();
    if (g_engine.m_events)
    {
        g_engine.m_events->RemoveListener(EventSetUintInput::c_id, this);
        g_engine.m_events->RemoveListener(EventPlayMusic::c_id, this);
        g_engine.m_events->RemoveListener(EventStopMusic::c_id, this);
    }
    if (m_playing.size())
    {
        for (u32 i = 0; i < m_playing.size(); ++i)
            m_playing[i]->Stop(-1.0f);
        Sleep(20);
        while (m_playing.size())
            Free(m_playing[0]);
    }
    for (u32 i = 0; i < m_free.size(); ++i)
    {
        MusicInstance* instance = m_free[i];
        s32 count = 0;
        while (!instance->IsFree())
        {
            Sleep(5);
            instance->Update(1.0f / 60.0f);
            if (++count > 200)
                break;
        }
        if (instance->IsFree())
            delete instance;
    }
    m_free.clear();
    DeleteMusics();
}

void MusicManager::Update(f32 seconds)
{
    u32 i;
    MusicInstance* instance;
    for (i = 0; i < c_count; ++i)
    {
        if (m_waiting[i].IsSet())
            m_waiting[i].Reset();
    }
    for (i = 0; i < m_playing.size(); ++i)
    {
        instance = m_playing[i];
        if (instance->IsPlaying())
            instance->Update(seconds);
        else
            Free(instance);
    }
    for (i = 0; i < m_free.size(); ++i)
        m_free[i]->Update(seconds);
}

void MusicManager::ReceiveEvent(GameEvent* event)
{
    if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
        SetInput(input->GetName(), input->GetValue());
    else if (EventPlayMusic* play = DynamicCast<EventPlayMusic>(event, EventPlayMusic::c_id))
    {
        if (play->GetMusic() != StringId::c_invalid.Get())
        {
            if (!m_musics[play->GetMusic()])
                m_waiting[play->GetMusic()] = *play;
            else
                Play(play->GetMusic(), play->GetPart(), play->GetFadeInTime(), play->GetFadeOutTime(), play->GetUnk28(), play->GetUnk2C(),
                    play->GetVolume(), play->GetBus(), play->GetUnk30(), play->GetDelay());
        }
    }
    else if (EventStopMusic* stop = DynamicCast<EventStopMusic>(event, EventStopMusic::c_id))
    {
        if (stop->GetMusic() != StringId::c_invalid.Get())
            Stop(stop->GetMusic(), stop->GetFadeTime(), stop->IsOnNext());
    }
}

void MusicManager::DeleteMusics()
{
    for (u32 i = 0; i < c_count; ++i)
    {
        Music* music = m_musics[i];
        if (music)
        {
            RemoveMusic(music);
            music->Release();
            delete music;
        }
    }
}

MusicInstance* MusicManager::Open(Music* music, f32 unk, const StringId bus)
{
    for (Vector<MusicInstance*>::Iterator i = m_free.begin(); i != m_free.end(); ++i)
    {
        MusicInstance* instance = *i;
        instance->Update(0.016f);
        if (instance->IsFree())
        {
            *i = m_free.back();
            m_free.pop_back();
            SoundBus* const& found = GetSound()->GetBus(bus);
            SoundBus* voiceBus = found;
            SoundHandle handle = SoundHandle::GetNew();
            instance->Reinit(0);
            instance->Init(music);
            instance->m_isMuted = 0;
            instance->SetBus(bus, voiceBus);
            instance->m_handle = handle;
            instance->m_state = BaseSoundInstance::State_Ready;
            m_playing.Add(handle, instance);
            GetSound()->AddInstance(instance);
            return instance;
        }
    }
    return NULL;
}

void MusicManager::Free(MusicInstance* instance)
{
    m_free.push_back(instance);
    m_playing.Remove(instance->m_handle);
    instance->Stop(0.0f);
    GetSound()->RemoveInstance(instance);
    instance->Reset(0);
    instance->Init(NULL);
}

void MusicManager::Play(u32 music, StringId part, f32 fadeInTime, f32 fadeOutTime, u32 unk, bbool unk2, f32 volume, StringId bus, f32 unk3, f32 delay)
{
    if (!GetSound()->m_isReady)
        return;
    MusicInstance* instance = FindPlaying(music);
    bbool isNew = 0;
    if (!instance)
    {
        instance = Open(m_musics[music], unk3, bus);
        if (!instance)
            return;
        isNew = 1;
    }
    else if (instance->m_node == part)
        return;
    bbool isNow = 0;
    if (unk == u32(-1) && !unk2)
        isNow = 1;
    if (instance->m_state == BaseSoundInstance::State_Ready)
        instance->SetDelay(delay, 0.0f);
    if (isNew || isNow)
        instance->Play(part, fadeInTime, 0.0f, volume, 1, 0, u32(-1), 0);
    else if (!instance->m_transitionChild && (!instance->IsStopping() || unk == u32(-1)))
    {
        MusicInstance* next = Open(instance->m_music, 0.0f, bus);
        if (next)
            instance->PlayTransitionChild(next, part, fadeInTime, fadeOutTime, volume, 1, unk2, unk);
    }
}

void MusicManager::Stop(u32 music, f32 fadeTime, bbool isOnNext)
{
    for (u32 i = 0; i < m_playing.size(); ++i)
    {
        MusicInstance* instance = m_playing[i];
        if (music == instance->m_id)
        {
            if (!isOnNext)
                instance->Stop(fadeTime);
            else
                instance->StopOnNext(isOnNext);
        }
    }
}

void MusicManager::StopAll(f32 fadeTime)
{
    for (u32 i = 0; i < m_playing.size(); ++i)
        m_playing[i]->Stop(fadeTime);
}

void MusicManager::SetVolume(u32 music, f32 volume)
{
    MusicInstance* instance = FindPlaying(music);
    if (instance)
        instance->SetLinearVolume(volume);
}

void MusicManager::SetInput(StringId name, u32 value)
{
    for (u32 i = 0; i < m_playing.size(); ++i)
        m_playing[i]->m_music->SetInput(name, value);
}

bbool MusicManager::PlaySound(SoundHandle sound, u32 music, f32 volume, bbool unk)
{
    MusicInstance* instance = FindPlaying(music);
    return instance ? instance->PlaySound(sound, volume, unk) : 0;
}

Music* MusicManager::GetMusic(u32 id) { return m_musics[id]; }

void MusicManager::AddMusic(Music* music)
{
    u32 id = music->GetId();
    if (id < c_count)
    {
        if (m_musics[id])
            RemoveMusic(m_musics[id]);
        m_musics[id] = music;
        if (m_waiting[id].IsSet())
        {
            Play(m_waiting[id].GetMusic(), m_waiting[id].GetPart(), m_waiting[id].GetFadeInTime(), m_waiting[id].GetFadeOutTime(), m_waiting[id].GetUnk28(),
                m_waiting[id].GetUnk2C(), m_waiting[id].GetVolume(), m_waiting[id].GetBus(), m_waiting[id].GetUnk30(), m_waiting[id].GetDelay());
            m_waiting[id].Reset();
        }
    }
}

void MusicManager::RemoveMusic(Music* music)
{
    u32 id = music->GetId();
    if (id < c_count)
    {
        for (u32 i = 0; i < m_playing.size(); ++i)
        {
            MusicInstance* instance = m_playing[i];
            if (instance->m_id == music->GetId())
                Free(instance);
        }
        m_musics[id] = NULL;
    }
}

}  // namespace engine

// The functions that are made from templates only match with this
#pragma inline_depth(7)
#include "FadeCurves.h"
#include "InputEvents.h"
#include "MusicManager.h"
#include "MusicTrackPlayers.h"
#include "ResourceManager.h"
#include "ReverbSettings.h"
#include "SoundBus.h"
#include "SoundCategories.h"
#include "SoundCommands.h"
#include "SoundConfig.h"
#include "SoundInstance.h"
#include "SoundInstances.h"
#include "SoundModifiers.h"
#include "SoundPlayer.h"
#include "SoundSystem.h"
#include "SoundThread.h"

namespace engine {

// The bus that all others play to
static const u32 c_masterBus = 0xABF3773E;

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

template <class T, class B>
inline bbool IsClass(u32 id)
{
    if (id == T::c_id)
        return 1;
    return id == B::c_id;
}

template <class T>
inline void* CreateAt(void* memory) { return new (memory) T; }

template <class T, class B>
inline void AddClass(ObjectFactory& factory)
{
    factory.Add(T::c_id, &CreateObject<T>, &CreateAt<T>, &IsClass<T, B>, 4, sizeof(T), 0);
}

SoundManager::SoundManager()
    : m_hasHeadphones(0),
      m_modifierFactory("SoundModifier"),
      m_commandFactory("SoundCommand"),
      m_instances(NULL),
      m_music(NULL),
      m_categories(NULL),
      m_trackPlayers(NULL),
      m_players(NULL),
      m_config(NULL),
      m_isReady(0),
      m_outputs(0),
      m_haveOutputsChanged(0),
      m_pauseMask(0),
      m_curves(NULL)
{
    AddClass<ScreenRollOff, SoundModifier>(m_modifierFactory);
    AddClass<ScreenRollOffXY, SoundModifier>(m_modifierFactory);
    AddClass<ZRollOff, SoundModifier>(m_modifierFactory);
    AddClass<SpatializedPanning, SoundModifier>(m_modifierFactory);
    AddClass<Doppler, SoundModifier>(m_modifierFactory);
    AddClass<BusVolumeCommand, SoundCommand>(m_commandFactory);
    AddClass<BusFilterCommand, SoundCommand>(m_commandFactory);
    AddClass<BusPitchCommand, SoundCommand>(m_commandFactory);
    AddClass<BusMixCommand, SoundCommand>(m_commandFactory);
    AddClass<AuxReverbCommand, SoundCommand>(m_commandFactory);
    g_engine.m_events->AddListener(EventSetBusVolume::c_id, this);
    g_engine.m_events->AddListener(EventSetBusFilter::c_id, this);
    g_engine.m_events->AddListener(EventSetBusPitch::c_id, this);
    g_engine.m_events->AddListener(EventSetReverbParams::c_id, this);
    g_engine.m_events->AddListener(EventSetBusEffect::c_id, this);
    g_engine.m_events->AddListener(EventBusMix::c_id, this);
    g_engine.m_events->AddListener(EventBusFade::c_id, this);
    g_engine.m_events->AddListener(EventSoundCommand::c_id, this);
    m_curves = new (MemoryId_Sound) FadeCurves;
}

SoundManager::~SoundManager()
{
    g_engine.m_events->RemoveListener(EventSetBusVolume::c_id, this);
    g_engine.m_events->RemoveListener(EventSetBusFilter::c_id, this);
    g_engine.m_events->RemoveListener(EventSetBusPitch::c_id, this);
    g_engine.m_events->RemoveListener(EventSetReverbParams::c_id, this);
    g_engine.m_events->RemoveListener(EventSetBusEffect::c_id, this);
    g_engine.m_events->RemoveListener(EventBusMix::c_id, this);
    g_engine.m_events->RemoveListener(EventBusFade::c_id, this);
    g_engine.m_events->RemoveListener(EventSoundCommand::c_id, this);
    delete m_instances;
    m_instances = NULL;
    delete m_music;
    m_music = NULL;
    delete m_categories;
    m_categories = NULL;
    delete m_trackPlayers;
    m_trackPlayers = NULL;
    delete m_players;
    m_players = NULL;
    delete m_curves;
    m_curves = NULL;
}

SoundHandle SoundManager::Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 offset)
{
    return m_instances->Play(resource, actor, component, unk, offset);
}

SoundHandle SoundManager::PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk)
{
    return m_instances->PlayStream(resource, actor, component, unk);
}

void SoundManager::Cancel(SoundHandle sound) { m_instances->Cancel(sound); }

void UpdateSound(f32 seconds)
{
    if (GetSound() && GetSoundAdapter())
    {
        GetSound()->Update(seconds);
        if (GetSoundAdapter()->IsReady())
            GetSoundAdapter()->Update(seconds);
    }
}

void SoundManager::Update(f32 seconds)
{
    if (m_isReady)
    {
        Singleton<SoundSystem>::s_instance->Update();
        UpdateMixes(seconds);
        m_instances->Update(seconds);
        m_music->Update(seconds);
        m_trackPlayers->Update(seconds);
        m_players->Update(seconds);
        m_categories->DeleteUnused();
        m_haveOutputsChanged = 0;
        UpdateHeadphones();
    }
}

void SoundManager::ReceiveEvent(GameEvent* event)
{
    if (!m_isReady)
        return;
    if (EventSetBusVolume* x = DynamicCast<EventSetBusVolume>(event, EventSetBusVolume::c_id))
        SetBusVolume(x->m_bus, x->m_volume, x->GetTime());
    else if (EventSetBusFilter* x = DynamicCast<EventSetBusFilter>(event, EventSetBusFilter::c_id))
        SetBusFilter(x->m_bus, x->GetType(), x->GetFrequency(), 1.0f, 0.5f);
    else if (EventSetBusPitch* x = DynamicCast<EventSetBusPitch>(event, EventSetBusPitch::c_id))
        SetBusPitch(x->m_bus, x->GetPitch());
    else if (EventSetReverbParams* x = DynamicCast<EventSetReverbParams>(event, EventSetReverbParams::c_id))
    {
        ReverbSettings settings;
        SetParams(settings, x->m_params);
        GetSoundAdapter()->SetReverb(settings, x->m_effect, x->m_time);
    }
    else if (EventSetBusEffect* x = DynamicCast<EventSetBusEffect>(event, EventSetBusEffect::c_id))
        SetBusEffect(x->m_bus, x->GetEffect(), x->GetVolume(), 0.5f);
    else if (EventBusMix* x = DynamicCast<EventBusMix>(event, EventBusMix::c_id))
    {
        if (x->m_isStart)
        {
            x->m_mix.m_id = x->m_name;
            StartMix(x->m_mix);
        }
        else
            StopMix(x->m_name);
    }
    else if (EventSoundCommand* x = DynamicCast<EventSoundCommand>(event, EventSoundCommand::c_id))
        Run(x->m_commands, StringId(x->m_unk4));
}

void SoundManager::Clear() { m_instances->Clear(); }

void SoundManager::StopAll()
{
    SoundThread::Get()->Stop();
    if (m_isReady)
    {
        for (Buses::Iterator i = m_buses.GetBegin(); i != m_buses.GetEnd(); ++i)
            delete i->m_second;
        m_buses.clear();
        if (m_config)
        {
            Path path(m_config->GetPath());
            g_engine.m_resources->ReleaseTemplate(path, ObjectReference());
            m_config = NULL;
        }
    }
    delete m_instances;
    m_instances = NULL;
    delete m_music;
    m_music = NULL;
    delete m_categories;
    m_categories = NULL;
    m_isReady = 0;
}

void SoundManager::Shutdown()
{
    SoundThread::Get()->Stop();
    m_isReady = 0;
}

void SoundManager::Init()
{
    static Path s_path = GetUnk300()->m_paths.Find("soundconfig_6db");
    m_instances = new (MemoryId_Sound) SoundInstances(64);
    m_music = new (MemoryId_Sound) MusicManager;
    m_categories = new (MemoryId_Sound) SoundCategories;
    m_isReady = 1;
    if (!s_path.IsDefault())
        m_config = g_engine.m_resources->GetTemplate<SoundConfig_Template>(s_path, ObjectReference());
    if (m_config)
    {
        u32 count = m_config->m_buses.size();
        for (u32 i = 0; i < count; ++i)
        {
            NamedSoundBus* bus = new (MemoryId_Sound) NamedSoundBus(&m_config->m_buses[i]);
            m_buses[bus->GetTemplate()->m_id.GetValue()] = bus;
        }
        if (count)
        {
            m_buses.Find(StringId(c_masterBus).Get());
            for (Buses::Iterator i = m_buses.GetBegin(); i != m_buses.GetEnd(); ++i)
            {
                NamedSoundBus* bus = i->m_second;
                if (bus->GetTemplate()->m_parents.size())
                {
                    m_buses.Find(StringId(bus->GetTemplate()->m_parents[0]).Get());
                    bus->SetParent(m_buses[bus->GetTemplate()->m_parents[0].GetValue()]);
                }
            }
            for (Buses::Iterator i = m_buses.GetBegin(); i != m_buses.GetEnd(); ++i)
            {
                NamedSoundBus* bus = i->m_second;
                NamedSoundBus* parent = static_cast<NamedSoundBus*>(bus->GetParent());
                u32 outputs = bus->GetTemplate()->m_unk38;
                while (parent)
                {
                    outputs &= parent->GetTemplate()->m_unk38;
                    parent = static_cast<NamedSoundBus*>(parent->GetParent());
                }
                bus->SetOutputs(outputs);
            }
        }
        m_music->Init();
        m_categories->Init(m_config->m_categories);
    }
    m_trackPlayers = new (MemoryId_Sound) MusicTrackPlayers(m_config);
    m_trackPlayers->Init();
    m_players = new (MemoryId_Sound) SoundPlayers;
    m_players->Init(*m_config);
    m_curves->Init(m_config->m_curves);
}

EventBusMix* SoundManager::GetMix(StringId name)
{
    EventBusMix* found = NULL;
    for (u32 i = 0; i < GetSound()->GetSettings()->m_mixes.size(); ++i)
    {
        if (GetSound()->GetSettings()->m_mixes[i].m_name == name)
            found = &GetSound()->GetSettings()->m_mixes[i];
    }
    return found;
}

void SoundManager::StartMix(const BusMix& mix)
{
    u32 index = 0;
    for (; index < m_mixes.size(); ++index)
    {
        if (mix.m_priority <= m_mixes[index].m_priority)
            break;
    }
    if (index < m_mixes.size())
        m_mixes.InsertIndex(index, mix);
    else
        m_mixes.push_back(mix);
    for (u32 i = 0; i < mix.m_buses.size(); ++i)
    {
        SoundBus_Template bus = mix.GetBus(i);
        bbool isChanged = 0;
        for (u32 j = 0; j < index; ++j)
        {
            if (m_mixes[j].FindBus(bus.m_id))
            {
                isChanged = 1;
                break;
            }
        }
        if (!isChanged)
        {
            SetBusVolume(bus.m_id, bus.m_volume, mix.GetFadeInTime());
            SetBusFilter(bus.m_id, bus.GetFilterType(), bus.GetFrequency(), bus.GetQuality(), mix.GetFadeInTime());
        }
    }
}

void SoundManager::StopMix(StringId name)
{
    for (u32 i = 0; i < m_mixes.size(); ++i)
    {
        if (m_mixes[i].m_id == name)
        {
            const BusMix& mix = m_mixes[i];
            for (u32 j = 0; j < mix.m_buses.size(); ++j)
            {
                bbool isLast = 1;
                SoundBus_Template bus = mix.GetBus(j);
                for (u32 k = 0; k < i; ++k)
                {
                    if (m_mixes[k].FindBus(bus.m_id))
                    {
                        isLast = 0;
                        break;
                    }
                }
                if (isLast)
                {
                    const SoundBus_Template* next = NULL;
                    for (u32 k = i + 1; k < m_mixes.size(); ++k)
                    {
                        next = m_mixes[k].FindBus(bus.m_id);
                        if (next)
                            break;
                    }
                    if (!next && m_config)
                        next = m_config->FindBus(bus.m_id);
                    if (next)
                    {
                        SetBusVolume(next->m_id, next->m_volume, mix.GetFadeOutTime());
                        SetBusFilter(next->m_id, next->GetFilterType(), next->GetFrequency(), next->GetQuality(), mix.GetFadeOutTime());
                    }
                }
            }
            m_mixes.EraseIndex(i);
            return;
        }
    }
}

f32 SoundManager::GetFadeTime(StringId name)
{
    const EventBusFade* fade = NULL;
    for (u32 i = 0; i < GetSound()->GetSettings()->m_fades.size(); ++i)
    {
        if (GetSound()->GetSettings()->m_fades[i].m_fade.m_name == name)
        {
            fade = &GetSound()->GetSettings()->m_fades[i];
            break;
        }
    }
    if (fade)
        return fade->m_fade.m_duration;
    return 0.0f;
}

void SoundManager::StartFade(StringId name)
{
    const EventBusFade* fade = NULL;
    for (u32 i = 0; i < GetSound()->GetSettings()->m_fades.size(); ++i)
    {
        if (GetSound()->GetSettings()->m_fades[i].m_fade.m_name == name)
        {
            fade = &GetSound()->GetSettings()->m_fades[i];
            break;
        }
    }
    if (fade)
    {
        Buses::Iterator i = m_buses.Find(StringId(fade->m_fade.m_bus).Get());
        if (i != m_buses.GetEnd())
        {
            NamedSoundBus* bus = i->m_second;
            if (fade->m_fade.m_isFadeIn)
                bus->FadeIn(fade->m_fade.m_duration);
            else
                bus->FadeOut(fade->m_fade.m_duration);
        }
    }
}

bbool SoundManager::IsFading(StringId name)
{
    const EventBusFade* fade = NULL;
    for (u32 i = 0; i < GetSound()->GetSettings()->m_fades.size(); ++i)
    {
        if (GetSound()->GetSettings()->m_fades[i].m_fade.m_name == name)
        {
            fade = &GetSound()->GetSettings()->m_fades[i];
            break;
        }
    }
    if (fade)
    {
        Buses::Iterator i = m_buses.Find(StringId(fade->m_fade.m_bus).Get());
        if (i != m_buses.GetEnd())
        {
            NamedSoundBus* bus = i->m_second;
            SoundBus::State state = bus->GetState();
            if (fade->m_fade.m_isFadeIn)
            {
                if (state == SoundBus::State_FadeIn)
                    return 1;
            }
            else if (state == SoundBus::State_FadeOut)
                return 1;
        }
    }
    return 0;
}

static inline const f32& GetLower(const f32& a, const f32& b) { return a < b ? a : b; }

void SoundManager::UpdateMixes(f32 seconds)
{
    for (u32 i = 0; i < m_mixes.size(); ++i)
    {
        BusMix& mix = m_mixes[i];
        if (mix.m_duration > 0.0f)
        {
            // This looks like a mistake of the game: the mix stops at once
            f32 left = GetLower(mix.m_duration - seconds, 0.0f);
            if (left == 0.0f)
                StopMix(mix.m_id);
            else
                mix.m_duration = left;
        }
    }
}

void SoundManager::SetPosition(SoundHandle sound, const Vec3& x)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance)
        instance->SetListenerPosition(x);
}

bbool SoundManager::IsPaused(SoundHandle sound)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance)
        return instance->IsSequence();
    return 0;
}

void SoundManager::Start(SoundHandle sound)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance)
        instance->Unk6C();
}

bbool SoundManager::StartWithMusic(SoundHandle sound, u32 music, f32 unk, u32 unk2)
{
    return m_music->PlaySound(sound, music, unk, unk2);
}

bbool SoundManager::StartWithTrack(SoundHandle sound, u32 mode, u32 unk)
{
    BaseSoundInstance* instance = FindInstance(sound);
    if (!instance || !instance->GetVoice())
        return 0;
    u32 set = 0;
    switch (mode)
    {
    case 1:
        set = 0;
        break;
    case 2:
        set = 1;
        break;
    }
    return m_trackPlayers->PlaySound(instance, set, unk);
}

bbool SoundManager::Start(SoundHandle sound, const SoundStart& start)
{
    BaseSoundInstance* instance = FindInstance(sound);
    if (!instance || !instance->GetVoice())
        return 0;
    instance->Start();
    return m_trackPlayers->PlaySound(instance, start.m_set, start.m_beat);
}

void SoundManager::Stop(SoundHandle sound)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance && Unshare(instance))
        instance->Stop(-1.0f);
}

bbool SoundManager::IsPlaying(SoundHandle sound)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance)
        return !instance->IsSequence() ? instance->IsPlaying() : instance->IsActive();
    return 0;
}

bbool SoundManager::GetUnkA4(SoundHandle sound)
{
    SoundInstance* instance = m_instances->Find(sound);
    if (instance)
        return instance->GetUnkA4();
    return 0;
}

void SoundManager::SetBusVolume(StringId name, Volume volume, f32 time)
{
    Buses::Iterator i = m_buses.Find(name.Get());
    if (i != m_buses.GetEnd())
        i->m_second->SetVolume(volume.Get(), time);
}

void SoundManager::SetBusFilter(StringId name, SoundBus_Template::FilterType type, f32 frequency, f32 quality, f32 time)
{
    Buses::Iterator i = m_buses.Find(name.Get());
    if (i != m_buses.GetEnd())
    {
        switch (type)
        {
        case SoundBus_Template::FilterType_LowPass:
            i->m_second->AddFilter(SoundFilter(SoundFilter::Type_LowPass, frequency, quality), time);
            break;
        case SoundBus_Template::FilterType_BandPass:
            i->m_second->AddFilter(SoundFilter(SoundFilter::Type_BandPass, frequency, quality), time);
            break;
        case SoundBus_Template::FilterType_HighPass:
            i->m_second->AddFilter(SoundFilter(SoundFilter::Type_HighPass, frequency, quality), time);
            break;
        case SoundBus_Template::FilterType_None:
            i->m_second->AddFilter(SoundFilter(), time);
            break;
        }
    }
}

void SoundManager::SetBusPitch(StringId name, f32 pitch)
{
    Buses::Iterator i = m_buses.Find(name.Get());
    if (i != m_buses.GetEnd())
        i->m_second->SetPitch(pitch, 0.5f);
}

void SoundManager::SetBusEffect(StringId name, u32 effect, f32 decibels, f32 time)
{
    Buses::Iterator i = m_buses.Find(name.Get());
    if (i != m_buses.GetEnd())
        i->m_second->SetEffect(effect, decibels, time);
}

void SoundManager::SetVolume(f32 decibels)
{
    Buses::Iterator i = m_buses.Find(StringId(c_masterBus).Get());
    if (i != m_buses.GetEnd())
        i->m_second->SetVolume(decibels, 0.0f);
}

SoundBus* SoundManager::GetBus(StringId name)
{
    Buses::Iterator i = m_buses.Find(name.Get());
    if (i != m_buses.GetEnd())
        return i->m_second;
    return NULL;
}

void SoundManager::StopMusic(f32 fadeTime) { m_music->StopAll(fadeTime); }

void SoundManager::SetMusicVolume(u32 music, f32 volume) { m_music->SetVolume(music, volume); }

Music* SoundManager::GetMusic(u32 id)
{
    if (m_music)
        return m_music->GetMusic(id);
    return NULL;
}

void SoundManager::AddMusic(Music* x)
{
    if (m_music)
        m_music->AddMusic(x);
}

void SoundManager::RemoveMusic(Music* x) { m_music->RemoveMusic(x); }

void SoundManager::AddInstance(BaseSoundInstance* x)
{
    for (u32 i = 0; i < x->GetResourceCount(); ++i)
    {
        TextureReference resource = x->GetResource(i);
        GetResources()->AddUser(resource);
        GetResources()->StartLoading(resource);
    }
    m_playing.Add(x);
}

void SoundManager::RemoveInstance(BaseSoundInstance* x)
{
    m_playing.RemoveAt(m_playing.Find(x));
    for (u32 i = 0; i < x->GetResourceCount(); ++i)
    {
        TextureReference resource = x->GetResource(i);
        if (resource.IsValid())
        {
            GetResources()->StopLoading(resource);
            GetResources()->ReleaseReference(resource);
        }
    }
}

SoundHandle SoundManager::Find(const SoundDescriptor_Template* descriptor)
{
    SoundInstance* instance = m_categories->Share(descriptor);
    if (instance)
        return instance->m_handle;
    return SoundHandle();
}

bbool SoundManager::Unshare(SoundInstance* x) { return m_categories->Unshare(x) == 0; }

void SoundManager::Pause(f32 time, u32 mask)
{
    u32 old = m_pauseMask;
    m_pauseMask |= mask;
    if (m_isReady)
    {
        f32 fadeTime = GetPauseTime();
        fadeTime = time < 0.0f ? fadeTime : time;
        for (BaseSoundInstance** i = m_playing.begin(); i != m_playing.end(); ++i)
            (*i)->Pause(fadeTime, mask);
    }
    if (m_pauseMask && !old)
        m_players->Pause();
}

void SoundManager::Resume(f32 time, u32 mask)
{
    u32 old = m_pauseMask;
    m_pauseMask ^= mask;
    if (m_isReady)
    {
        f32 fadeTime = GetResumeTime();
        fadeTime = time < 0.0f ? fadeTime : time;
        for (BaseSoundInstance** i = m_playing.begin(); i != m_playing.end(); ++i)
            (*i)->Resume(fadeTime, mask);
    }
    if (!m_pauseMask && old)
        m_players->Resume();
}

void SoundManager::Run(const Vector<SoundCommand*>& commands, StringId sender)
{
    for (SoundCommand* const* i = commands.begin(); i != commands.end(); ++i)
    {
        FactoryObject* command = *i;
        if (BusVolumeCommand* x = DynamicCast<BusVolumeCommand>(command, BusVolumeCommand::c_id))
            RunVolume(x);
        else if (BusPitchCommand* x = DynamicCast<BusPitchCommand>(command, BusPitchCommand::c_id))
            RunPitch(x);
        else if (BusFilterCommand* x = DynamicCast<BusFilterCommand>(command, BusFilterCommand::c_id))
            RunFilter(x);
        else if (AuxReverbCommand* x = DynamicCast<AuxReverbCommand>(command, AuxReverbCommand::c_id))
            RunReverb(x);
        else if (BusMixCommand* x = DynamicCast<BusMixCommand>(command, BusMixCommand::c_id))
            RunMix(x, sender);
    }
}

inline bbool SoundManager::HasBus(StringId name) const
{
    bbool exists = m_config != NULL;
    if (exists)
        exists = m_config->FindBus(name) != NULL;
    return exists;
}

void SoundManager::RunVolume(const BusVolumeCommand* command)
{
    for (const StringId* i = command->m_buses.begin(); i != command->m_buses.end(); ++i)
    {
        if (HasBus(*i))
            SetBusVolume(*i, command->m_volume, command->m_time);
    }
}

void SoundManager::RunPitch(const BusPitchCommand* command)
{
    for (const StringId* i = command->m_buses.begin(); i != command->m_buses.end(); ++i)
    {
        if (HasBus(*i))
            SetBusPitch(*i, command->m_pitch);
    }
}

void SoundManager::RunFilter(const BusFilterCommand* command)
{
    for (const StringId* i = command->m_buses.begin(); i != command->m_buses.end(); ++i)
    {
        if (HasBus(*i))
            SetBusFilter(*i, command->m_type, command->m_frequency, 1.0f, 0.5f);
    }
}

void SoundManager::RunReverb(const AuxReverbCommand* command)
{
    StringId name = command->m_name;
    if (!name.IsValid())
        return;
    s32 index = -1;
    s32 count = m_reverbs.size();
    for (s32 i = 0; i < count; ++i)
    {
        if (m_reverbs[i].m_name == name)
        {
            index = i;
            break;
        }
    }
    if (command->m_isStart)
    {
        if (index != -1)
            m_reverbs.EraseIndex(index);
        m_reverbs.push_back(*command);
        StartReverb(command);
    }
    else if (index != -1)
    {
        AuxReverbCommand old = m_reverbs[index];
        m_reverbs.EraseIndex(index);
        // The last one is heard
        if (index == m_reverbs.size())
        {
            if (m_reverbs.size())
                StartReverb(&m_reverbs[m_reverbs.size() - 1]);
            else
            {
                old.m_volume = 0.0f;
                old.m_time = command->m_time;
                StartReverb(&old);
            }
        }
    }
}

void SoundManager::StartReverb(const AuxReverbCommand* command)
{
    ReverbSettings settings;
    SetParams(settings, command->m_params);
    if (command->m_volume > 0.0f)
        GetSoundAdapter()->SetReverb(settings, command->m_effect, command->m_time);
    u32 i = 0;
    if (command->m_buses.size())
    {
        for (; i < command->m_buses.size(); ++i)
            SetBusEffect(command->m_buses[i], command->m_effect, command->m_volume, command->m_time);
    }
}

void SoundManager::RunMix(BusMixCommand* command, StringId sender)
{
    if (command->m_isStart)
    {
        command->m_mix.m_id = command->m_name;
        StartMix(command->m_mix);
    }
    else
        StopMix(command->m_name);
}

void SoundManager::UpdateHeadphones()
{
    bbool hasHeadphones = GetInputEvents()->HasHeadphones();
    if (hasHeadphones && !m_hasHeadphones)
    {
        m_hasHeadphones = 1;
        AddHeadphones();
    }
    else if (!hasHeadphones && m_hasHeadphones)
    {
        m_hasHeadphones = 0;
        RemoveHeadphones();
    }
}

void SoundManager::AddHeadphones()
{
    m_outputs |= SoundOutputs_Headphones;
    m_haveOutputsChanged = 1;
    if (m_config)
        StartMix(m_config->m_headphoneMix);
}

void SoundManager::RemoveHeadphones()
{
    m_outputs &= ~SoundOutputs_Headphones;
    m_haveOutputsChanged = 1;
    if (m_config)
        StopMix(StringId(g_headphoneMixName));
}

BaseSoundInstance* SoundManager::FindInstance(SoundHandle handle)
{
    BaseSoundInstance* instance = m_music->FindInstance(handle);
    if (instance)
        return instance;
    return m_instances->Find(handle);
}

void SoundManager::RemoveSound(BaseSoundInstance* x) { m_trackPlayers->RemoveSound(x); }

void SoundCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusVolumeCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusVolumeCommand::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundCommand::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeIds(serializer, m_buses);
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_volume));
    serializer.SerializeF32(NULL, m_time);
}

void BusFilterCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusFilterCommand::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundCommand::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeIds(serializer, m_buses);
    serializer.SerializeF32(NULL, m_frequency);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    DescribeValue(serializer, SoundBus_Template::FilterType_LowPass);
    DescribeValue(serializer, SoundBus_Template::FilterType_BandPass);
    DescribeValue(serializer, SoundBus_Template::FilterType_None);
    DescribeValue(serializer, SoundBus_Template::FilterType_HighPass);
    serializer.EndEnum();
}

void BusPitchCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusPitchCommand::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundCommand::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeIds(serializer, m_buses);
    serializer.SerializeF32(NULL, m_pitch);
}

inline void AuxReverbParams::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AuxReverbParams::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_reflectionsDelay);
    serializer.SerializeU8(NULL, m_reverbDelay);
    serializer.SerializeU8(NULL, m_rearDelay);
    serializer.SerializeU8(NULL, m_positionLeft);
    serializer.SerializeU8(NULL, m_positionRight);
    serializer.SerializeU8(NULL, m_matrixLeft);
    serializer.SerializeU8(NULL, m_matrixRight);
    serializer.SerializeU8(NULL, m_earlyDiffusion);
    serializer.SerializeU8(NULL, m_lateDiffusion);
    serializer.SerializeU8(NULL, m_lowGain);
    serializer.SerializeU8(NULL, m_lowCutoff);
    serializer.SerializeU8(NULL, m_highGain);
    serializer.SerializeU8(NULL, m_highCutoff);
    serializer.SerializeF32(NULL, m_filterFrequency);
    serializer.SerializeF32(NULL, m_filterMain);
    serializer.SerializeF32(NULL, m_filterHigh);
    serializer.SerializeF32(NULL, m_reflectionsGain);
    serializer.SerializeF32(NULL, m_reverbGain);
    serializer.SerializeF32(NULL, m_decayTime);
    serializer.SerializeF32(NULL, m_density);
    serializer.SerializeF32(NULL, m_roomSize);
    serializer.SerializeS32(NULL, m_disablesLateField);
    serializer.SerializeF32(NULL, m_room);
    serializer.SerializeF32(NULL, m_roomHigh);
    serializer.SerializeF32(NULL, m_roomDecayTime);
    serializer.SerializeF32(NULL, m_roomDecayHigh);
    serializer.SerializeF32(NULL, m_roomReflections);
    serializer.SerializeF32(NULL, m_roomReflectionsDelay);
    serializer.SerializeF32(NULL, m_roomReverb);
    serializer.SerializeF32(NULL, m_roomReverbDelay);
    serializer.SerializeF32(NULL, m_roomDiffusion);
    serializer.SerializeF32(NULL, m_roomDensity);
    serializer.SerializeF32(NULL, m_highReference);
    serializer.SerializeS32(NULL, m_earlyPattern);
    serializer.SerializeU32(NULL, m_earlyPattern2);
    serializer.SerializeU32(NULL, m_latePattern);
    serializer.SerializeF32(NULL, m_earlyScaler);
    serializer.SerializeF32(NULL, m_lateScaler);
    serializer.SerializeF32(NULL, m_wetVolume);
    serializer.SerializeF32(NULL, m_coloration);
    serializer.SerializeF32(NULL, m_mix);
    serializer.SerializeF32(NULL, m_time);
    serializer.SerializeF32(NULL, m_damping);
    serializer.SerializeF32(NULL, m_preDelay);
}

void AuxReverbCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AuxReverbCommand::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundCommand::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeS32(NULL, m_isStart);
    SerializeIds(serializer, m_buses);
    serializer.SerializeF32(NULL, m_volume);
    serializer.SerializeU32(NULL, m_effect);
    SerializeMember(serializer, m_params, flags);
    serializer.SerializeF32(NULL, m_time);
}

void BusMixCommand::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusMixCommand::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SoundCommand::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeS32(NULL, m_isStart);
    SerializeMember(serializer, m_mix, flags);
}

}  // namespace engine

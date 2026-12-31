#include "StreamInstance.h"
#include "Engine.h"
#include "FloatMath.h"
#include "InputEvents.h"
#include "Random.h"
#include "Serializer.h"
#include "Sound.h"
#include "SoundBus.h"
#include "SoundComponent.h"
#include "SoundModifier.h"
#include "SoundThread.h"

#include <algorithm>

namespace engine {

// Gives an object the values of another one
template <class T>
void CopyObject(T* from, T* to, u32 writeFlags, u32 readFlags)
{
    Archive archive(4, 0, 0);
    BinarySerializer serializer;
    serializer.Init(&archive, 0, NULL);
    from->Serialize(serializer, writeFlags);
    serializer.StartReading();
    to->Serialize(serializer, readFlags);
}

template <class T>
void CopyObject(T* from, T* to)
{
    CopyObject(from, to, 0x80, 0x40);
}

SoundInstance::SoundInstance() :
    m_resource(TextureReference::c_none),
    m_position(Vec3::c_zero),
    m_unk5C(Vec3::c_zero),
    m_unk98(1.0f),
    m_unk9C(2),
    m_unkA0(20000.0f),
    m_unkA4(0),
    m_unkA8(0),
    m_sequence(NULL),
    m_outputs(1),
    m_unkB4(u32(-1)),
    m_unkB8(u32(-1)),
    m_unkBC(0),
    m_unkC0(0),
    m_isSequence(0),
    m_isLast(0),
    m_stopMode(SoundDescriptor_Template::StopMode_PlayEnd),
    m_ownOutputs(0),
    m_isChanged(0)
{
}

SoundInstance::~SoundInstance()
{
    Stop(-1.0f);
    Close();
}

bbool SoundInstance::Open(void* data, const VoiceParams& params)
{
    m_state = State_Ready;
    return 1;
}

inline void SoundInstance::StopWaiting()
{
    if (GetVoice()->IsSynchronized())
    {
        SoundLock lock;
        GetVoice()->StopSynchronizing();
    }
}

void SoundInstance::StopNow()
{
    if (m_state != State_Stopped && m_state != State_None)
    {
        GetSound()->RemoveSound(this);
        StopWaiting();
        u32 controllers = GetVoice()->HasOutput(SoundOutputs_Controller1) ? 1 : 0;
        controllers |= GetVoice()->HasOutput(SoundOutputs_Controller2) ? 2 : 0;
        controllers |= GetVoice()->HasOutput(SoundOutputs_Controller3) ? 4 : 0;
        controllers |= GetVoice()->HasOutput(SoundOutputs_Controller4) ? 8 : 0;
        GetInputEvents()->StopSpeakers(controllers);
        GetVoice()->Close();
        GetVoice()->Unk28();
        m_state = State_Stopped;
    }
}

void SoundInstance::Close()
{
    m_actor = ObjectReference();
    m_isLast = 0;
    m_isSequence = 0;
    DeleteModifiers();
    m_resource.Clear();
    Clear();
    m_sequence = NULL;
}

void SoundInstance::DeleteModifiers()
{
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
    {
        delete m_modifiers[i];
        m_modifiers[i] = NULL;
    }
    m_modifiers.Resize(0);
}

bbool SoundInstance::IsPlaying()
{
    if (m_state == State_Waiting)
        return 1;
    if (m_state == State_Stopped || m_state == State_None)
        return 0;
    return GetFirstVoice()->IsPlaying();
}

bbool SoundInstance::IsActive()
{
    if (m_state == State_Stopped || m_state == State_None)
        return 0;
    return 1;
}

void SoundInstance::Init(ObjectReference actor, SoundComponent* component, u32 outputs)
{
    m_ownOutputs = outputs;
    for (u32 i = 0; i < component->GetDescriptor()->m_params.m_modifiers.size(); ++i)
    {
        SoundModifier* from = component->GetDescriptor()->m_params.m_modifiers[i];
        SoundModifier* modifier = DynamicCast<SoundModifier>(static_cast<FactoryObject*>(from->Create()), SoundModifier::c_id);
        CopyObject(from, modifier);
        m_modifiers.Add(modifier);
    }
    m_actor = actor;
    const SoundDescriptor_Template* descriptor = component->GetDescriptor();
    RandomGenerator& random = RandomGenerator::Get();
    f32 ownVolume = component->GetDescriptor()->m_volume.m_decibels;
    f32 volume = random.GetFloat(descriptor->m_params.m_unk10.m_decibels, descriptor->m_params.m_unk14.m_decibels);
    volume += ownVolume;
    if (volume > 0.0f)
        volume = 0.0f;
    m_volume = volume;
    m_unk98 = RandomGenerator::Get().GetFloat(descriptor->m_params.m_unk18, descriptor->m_params.m_unk1C);
    m_fadeInTime = descriptor->m_params.m_unk20;
    m_fadeOutTime = descriptor->m_params.m_unk24;
    m_unk9C = descriptor->m_params.m_unk2C;
    m_unkA0 = descriptor->m_params.m_unk28;
    if (descriptor->m_params.m_playMode == SoundParams::PlayMode_Sequence)
    {
        m_isSequence = 1;
        m_unkA4 = 0;
    }
    else
    {
        m_isSequence = 0;
        m_unkA4 = descriptor->m_params.m_loops;
    }
    m_unkA8 = descriptor->m_params.m_unk0;
    f32 randomDelay = descriptor->m_params.m_unk34;
    SetDelay(descriptor->m_params.m_unk30, randomDelay);
    m_unkB4 = descriptor->m_params.m_unk44;
    m_unkB8 = descriptor->m_params.m_unk48;
    m_unkBC = descriptor->m_params.m_unk4C;
    m_unkC0 = descriptor->m_params.m_unk50;
    m_pauseMask = ~component->GetDescriptor()->m_unkBC;
    SoundBus* bus = GetSound()->GetBus(component->GetSequence()->GetCategory());
    GetVoice()->SetBus(bus);
    m_outputs = component->GetDescriptor()->m_unkC0;
    if (bus)
        m_outputs &= static_cast<NamedSoundBus*>(bus)->GetOutputs();
    u32 allOutputs = m_outputs | GetSound()->m_outputs;
    if (outputs)
    {
        allOutputs = outputs;
        m_outputs = outputs;
    }
    GetVoice()->SetOutputs(allOutputs);
    m_sequence = component->GetSequence();
    m_stopMode = component->GetDescriptor()->m_stopMode;
}

f32 SoundInstance::GetModifiedPan()
{
    f32 pan = 0.0f;
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
        pan += m_modifiers[i]->GetPan(this);
    return Clamp(pan, -1.0f, 1.0f);
}

f32 SoundInstance::GetModifiedPitch()
{
    f32 pitch = 1.0f;
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
        pitch *= Clamp(m_modifiers[i]->GetPitch(this), 0.1f, 1.9f);
    return Clamp(pitch * m_unk98, 0.1f, 1.9f);
}

void SoundInstance::UpdateVolume()
{
    f32 volume = 1.0f;
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
        volume *= m_modifiers[i]->GetVolume(this);
    m_unk8 = SoundDecibels::Get()->GetDecibels(volume);
    f32 decibels = m_volume + m_unk8 + GetFadeVolume();
    f32 highest = 0.0f;
    m_playedVolume = Min(highest, Max(decibels, -100.0f));
    GetVoice()->SetVolume(m_playedVolume + highest);
}

void SoundInstance::Update(f32 seconds)
{
    UpdateFades(seconds);
    if (!IsPlaying())
    {
        if (GetVoice()->IsSynchronized())
            UpdateVoice(0);
        if (m_isSequence && m_sequence)
        {
            u32 file;
            if (m_isLast)
                file = m_sequence->GetNextLast();
            else
                file = m_sequence->GetNext();
            TextureReference resource = TextureReference::c_none;
            if (file != u32(-1))
            {
                StopWaiting();
                GetVoice()->Close();
                GetVoice()->Unk28();
                Reset(1);
                DeleteModifiers();
                if (m_sequence->GetComponent())
                    resource = m_sequence->GetComponent()->GetResource(file);
                if (resource.IsValid())
                {
                    if (m_sequence->GetComponent()->GetDescriptor()->m_isStream)
                    {
                        StreamResource* stream = reinterpret_cast<StreamResource*>(resource.Get());
                        if (stream)
                        {
                            Unk78();
                            VoiceParams params(0, 0, 0, 0.0f);
                            if (Open(stream->GetFile(), params))
                            {
                                static_cast<StreamInstance*>(this)->m_stream = stream;
                                Init(m_actor, m_sequence->GetComponent(), m_ownOutputs);
                                Unk6C();
                            }
                        }
                    }
                    else
                    {
                        Sound* sound = reinterpret_cast<Sound*>(resource.Get());
                        if (sound)
                        {
                            VoiceParams params(0, 0, 0, 0.0f);
                            if (Open(sound->GetFile(), params))
                            {
                                Init(m_actor, m_sequence->GetComponent(), m_ownOutputs);
                                Unk6C();
                            }
                        }
                    }
                }
            }
            else
            {
                m_sequence->Restart();
                StopNow();
                return;
            }
        }
        else
            return;
    }
    if (m_state == State_Waiting)
    {
        if (m_delay <= 0.0f)
            Unk6C();
    }
    else if (m_state == State_Stopping)
    {
        if (!IsFading())
        {
            StopNow();
            return;
        }
    }
    u32 outputs = m_outputs | GetSound()->GetOutputs();
    if (m_ownOutputs)
        outputs = m_ownOutputs;
    GetVoice()->SetOutputs(outputs);
    UpdateVolume();
    UpdateVoice(GetSound()->m_haveOutputsChanged == 1);
    f32 pan = GetModifiedPan();
    GetVoice()->SetPan(pan);
    f32 pitch = GetModifiedPitch();
    GetVoice()->SetPitch(pitch);
    SoundFilter filter = GetFilter();
    GetVoice()->SetFilter(filter);
}

inline bbool SoundInstance::StartsWithoutTrack()
{
    bbool starts = 1;
    u32 track = m_unkB4;
    bbool hasNoTrack = 1;
    if (track != u32(-1) && m_unkBC)
        hasNoTrack = 0;
    if (!hasNoTrack)
    {
        if (GetSound()->StartWithTrack(m_handle, track, m_unkC0))
            starts = 0;
    }
    return starts;
}

inline bbool SoundInstance::StartsWithoutMusic()
{
    bbool starts = 1;
    u32 music = m_unkB4;
    bbool hasNoMusic = 1;
    if (music != u32(-1) && m_unkB8 != u32(-1))
        hasNoMusic = 0;
    if (!hasNoMusic)
    {
        u32 unk = m_unkB8;
        if (GetSound()->StartWithMusic(m_handle, music, 0.0f, unk))
            starts = 0;
    }
    return starts;
}

void SoundInstance::Unk6C()
{
    FadeIn();
    f32 pan = GetModifiedPan();
    GetVoice()->SetPan(pan);
    f32 pitch = GetModifiedPitch();
    GetVoice()->SetPitch(pitch);
    SoundFilter filter = GetFilter();
    GetVoice()->SetFilter(filter);
    if (m_fadeInTime > 0.0f)
    {
        m_playedVolume = -100.0f;
        GetVoice()->SetVolume(m_playedVolume);
    }
    else
        UpdateVolume();
    if (m_delay <= 0.0f)
    {
        if (StartsWithoutTrack() && StartsWithoutMusic())
        {
            UpdateVoice(1);
            GetVoice()->Unk30();
            m_state = State_Playing;
        }
    }
    u32 controllers = GetVoice()->HasOutput(SoundOutputs_Controller1) ? 1 : 0;
    controllers |= GetVoice()->HasOutput(SoundOutputs_Controller2) ? 2 : 0;
    controllers |= GetVoice()->HasOutput(SoundOutputs_Controller3) ? 4 : 0;
    controllers |= GetVoice()->HasOutput(SoundOutputs_Controller4) ? 8 : 0;
    GetInputEvents()->StartSpeakers(controllers);
}

void SoundInstance::Stop(f32 time)
{
    GetSound()->RemoveSound(this);
    if (GetVoice())
        StopWaiting();
    if (m_isSequence && m_sequence)
    {
        m_sequence->SkipMiddle();
        m_isLast = 1;
        if (m_stopMode == SoundDescriptor_Template::StopMode_FadeOut)
            FadeOut(time);
    }
    else
        FadeOut(time);
}

SoundFilter SoundInstance::GetFilter()
{
    SoundFilter result;
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
    {
        if (m_modifiers[i]->HasFilter())
            result = std::min(result, m_modifiers[i]->GetFilter(this));
    }
    return result;
}

const SoundDescriptor_Template* SoundInstance::GetDescriptor() const
{
    const SoundDescriptor_Template* descriptor = NULL;
    if (m_sequence)
        descriptor = m_sequence->GetComponent()->GetDescriptor();
    return descriptor;
}

u32 SoundInstance::GetResourceCount()
{
    if (m_isSequence && m_sequence)
        return m_sequence->GetComponent()->GetResourceCount();
    return 1;
}

TextureReference SoundInstance::GetResource(u32 i)
{
    if (m_isSequence && m_sequence)
        return m_sequence->GetComponent()->GetResource(i);
    return i == 0 ? m_resource : TextureReference::c_none;
}

void SoundInstance::SetResource(const TextureReference& x) { m_resource = x; }

StringId SoundInstance::GetCategory()
{
    if (GetDescriptor())
        return GetDescriptor()->m_category;
    return StringId::s_invalid;
}

void SoundInstance::UpdateVoice(bbool isForced)
{
    if (GetVoice())
    {
        bbool isChanged = m_isChanged.IsSet();
        if (isChanged)
            m_isChanged.Set(0);
        GetVoice()->Unk1C(isForced || isChanged);
    }
}

}  // namespace engine

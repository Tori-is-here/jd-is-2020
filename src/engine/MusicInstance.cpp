#include "MusicInstance.h"
#include "Engine.h"
#include "MusicPartResource.h"

namespace engine {

// Does nothing in this version of the game
void Print(const char* format, ...);

// The names of the states are gone
static inline const char* GetStateName(BaseSoundInstance::State) { return NULL; }

void MusicInstance::Init(Music* music)
{
    Print("0x%x MusicInstance::init music 0x%x", this, music);
    m_music = music;
    if (m_music)
    {
        m_id = m_music->GetId();
        m_unk534 = 0.0f;
        m_transitionTime = 0.0f;
        m_node = StringId();
    }
}

bbool MusicInstance::IsFree() { return m_stream.Unk354784() != 0; }

// The game never calls this, and only the text of it is left. The same goes for
// the other functions here that do nothing else
void MusicInstance::Clear() { Print("0x%x MusicInstance::clear", this); }

void MusicInstance::Reinit(u64 unk)
{
    m_voice.Unk5D64A0();
    m_stream.Unk35D908(unk);
    m_nextPart = NULL;
    m_part = NULL;
    m_position.Set(Position());
    m_waitingToReinit = 0;
    Print("0x%x MusicInstance::reinit setting m_waitingToReinit = bfalse", this);
    Reset(1);
}

void MusicInstance::Update(f32 seconds)
{
    Print("0x%x MusicInstance::update calling stop because of start of transition voice", this);
    const char* isStopped = "TRUE";
    if (m_state != State_Stopped)
        isStopped = "false";
    Print("0x%x MusicInstance::update calling stopVoice isStopped: %s - %s", this, isStopped, GetStateName(m_state));
}

void MusicInstance::Play(StringId node, f32 fadeInTime, f32 fadeOutTime, f32 volume, bbool unk, bbool unk2, u32 unk3, bbool unk4)
{
    Print("0x%x MusicInstance::play setting next node to play _fadeInTime %.3f _fadeOutTime %.3f m_state %s m_nextVolumeDecibel %.3f m_waitingToReinit: %s",
        this, fadeInTime, fadeOutTime, GetStateName(m_state), m_nextVolumeDecibel, m_waitingToReinit ? "true" : "false");
    Print("0x%x MusicInstance::play hasValidStream() || isPlaying() -> not doing anything _fadeInTime %.3f _fadeOutTime %.3f m_state %s m_nextVolumeDecibel %.3f m_waitingToReinit: %s",
        this, fadeInTime, fadeOutTime, GetStateName(m_state), m_nextVolumeDecibel, m_waitingToReinit ? "true" : "false");
    Print("0x%x MusicInstance::play really playing now _fadeInTime %.3f _fadeOutTime %.3f m_state %s m_nextVolumeDecibel %.3f m_waitingToReinit: %s",
        this, fadeInTime, fadeOutTime, GetStateName(m_state), m_nextVolumeDecibel, m_waitingToReinit ? "true" : "false");
    Print("0x%x MusicInstance::play result->m_musicLeaf.m_partName <%s> part 0x%x", this, NULL, m_part);
}

void MusicInstance::PlayTransitionChild(MusicInstance* child, StringId node, f32 fadeInTime, f32 fadeOutTime, f32 volume, bbool unk, bbool unk2, u32 unk3)
{
    Print("0x%x MusicInstance::playTransitionChild 0x%x hasValidStream() || isPlaying() -> not doing anything m_state %s m_nextVolumeDecibel %.3f m_waitingToReinit: %s",
        this, child, GetStateName(m_state), m_nextVolumeDecibel, m_waitingToReinit ? "true" : "false");
    child->Play(node, fadeInTime, fadeOutTime, volume, unk, unk2, unk3, 0);
    m_transitionChild = child;
    m_transitionTime = fadeOutTime;
}

void MusicInstance::StopVoice()
{
    Print("0x%x MusicInstance::stopVoice", this);
    Print("0x%x MusicInstance::stopVoice called during transition 0x%x", this, m_transitionChild);
    m_waitingToReinit = 1;
    Print("0x%x MusicInstance::stopVoice setting m_waitingToReinit = btrue", this);
}

void MusicInstance::Stop(f32 fadeTime) { Print("0x%x MusicInstance::stop, fadeTime : %f", this, fadeTime); }

void MusicInstance::StopOnNext(bbool next) { Print("0x%x MusicInstance::stopOnNext, next : %d", this, next); }

bbool MusicInstance::IsStopping() const { return m_state == State_Stopping; }

void MusicInstance::SetLinearVolume(f32 x)
{
    if (m_volume != x)
        Print("0x%x MusicInstance::setLinearVolume %.3f (%s)", this, x, m_isMuted ? "MUTED" : "not muted");
    m_voice.SetVolume(m_isMuted ? -100.0f : x);
}

void MusicInstance::Mute(bbool x)
{
    m_isMuted = x;
    Print("0x%x MusicInstance::mute %s", this, x ? "TRUE" : "FALSE");
}

void MusicInstance::SetBus(StringId name, SoundBus* bus)
{
    m_bus = name;
    Voice* voice = &m_voice;
    voice->SetBus(bus);
}

MusicPartResource* MusicInstance::GetNextPart()
{
    Print("0x%x MusicInstance::getNextPart m_musicLeaf.m_partName <%s> part 0x%x", this, NULL, m_nextPart);
    Print("0x%x MusicInstance::getNextPart returning NULL ", this);
    return NULL;
}

bbool MusicInstance::PlaySound(SoundHandle sound, f32 volume, bbool unk)
{
    BaseSoundInstance* instance = GetSound()->FindInstance(sound);
    if (instance && instance->GetVoice())
        return m_voices.Add(instance->GetVoice(), volume, unk);
    return 0;
}

}  // namespace engine

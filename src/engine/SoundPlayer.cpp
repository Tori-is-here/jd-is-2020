#include "SoundPlayer.h"
#include "Engine.h"
#include "SoundBus.h"
#include "WiiVoice.h"

namespace engine {

void SleepSound(u32 milliseconds);

SoundPlayer::SoundPlayer(StringId name, u32 channelCount)
    : m_position(16, Position(0, 0.0f)), m_name(name), m_channelCount(channelCount), m_voice(channelCount), m_frame(0), m_listener(NULL),
      m_isPaused(0)
{
}

SoundPlayer::~SoundPlayer() {}

void SoundPlayer::Open(SoundStream* stream, StringId busName)
{
    if (m_listener)
        m_voice.Allocate(m_channelCount << 10);
    else
        m_voice.Allocate(SoundOutput::Get()->GetSmallBufferSize(m_channelCount));
    if (!m_voice.IsOpen())
    {
        VoiceParams params(0, 0, 0, 0.0f);
        m_voice.Open(stream, params);
        m_bus = busName;
        SoundBus* bus = GetSound()->GetBus(m_bus);
        m_voice.SetBus(bus);
        bbool isMuted = 1;
        if (bus)
            isMuted = static_cast<NamedSoundBus*>(bus)->IsMuted();
        isMuted |= GetSound()->m_isMuted;
        m_voice.SetMuted(isMuted);
        SoundOutput::Get()->m_mixer->Add(&m_voice);
        if (m_listener)
            m_voice.SetOwner(this);
        m_voice.SetSource(stream);
        m_voice.Unk1C(1);
        m_voice.SetOwner(this);
    }
}

void SoundPlayer::Close()
{
    m_voice.Close();
    SleepSound(20);
    m_voice.Unk28();
    m_voice.Free();
}

void SoundPlayer::Start()
{
    m_voice.Unk30();
    if (m_listener)
        m_voice.Update();
    m_isPaused = 0;
}

void SoundPlayer::Stop() { m_voice.Close(); }

void SoundPlayer::Update(f32 seconds)
{
    Position position = m_position.Get();
    m_frame = position.m_frame;
    if (!m_listener)
        m_voice.Update();
    bbool isChanged = 0;
    if (GetSound()->m_hasMutedChanged)
    {
        isChanged = 1;
        bbool isMuted = 1;
        SoundBus* bus = GetSound()->GetBus(m_bus);
        if (bus)
            isMuted = static_cast<NamedSoundBus*>(bus)->IsMuted();
        isMuted |= GetSound()->m_isMuted;
        m_voice.SetMuted(isMuted);
    }
    m_voice.Unk1C(isChanged);
}

void SoundPlayer::SetPosition(u64 frame)
{
    if (m_listener)
    {
        m_listener->Unk0C();
        m_voice.Update();
    }
    m_position.Set(Position(frame * 48000 / 32000));
}

void SoundPlayer::Pause()
{
    if (GetVoice() && m_voice.IsPlaying() && !m_isPaused)
    {
        m_voice.Pause();
        m_isPaused = 1;
    }
}

void SoundPlayer::Resume()
{
    if (GetVoice() && m_voice.IsPlaying() && m_isPaused)
    {
        m_voice.Resume();
        m_isPaused = 0;
    }
}

}  // namespace engine

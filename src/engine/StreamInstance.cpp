#include "StreamInstance.h"
#include "WiiVoice.h"

namespace engine {

StreamInstance::StreamInstance(u32 count) : m_source(count), m_voice(NULL), m_stream(NULL), m_isClosing(0)
{
    m_voice = new (MemoryId_Sound) StreamVoice(count);
    m_voice->Allocate(SoundOutput::Get()->GetBufferSize(2, count));
}

StreamInstance::~StreamInstance()
{
    Close();
    delete m_voice;
    m_voice = NULL;
}

bbool StreamInstance::Open(void* data, const VoiceParams& params)
{
    SoundInstance::Open(data, params);
    m_voice->Unk5D64A0();
    bbool isOpen = m_voice->Open(data, params);
    if (isOpen)
        SoundOutput::Get()->m_mixer->Add(m_voice);
    return isOpen;
}

void StreamInstance::Update(f32 seconds)
{
    SoundInstance::Update(seconds);
    if (IsPlaying())
    {
        m_source.Unk0C(IsPlaying() != 0);
        m_voice->Update();
    }
    if (m_isClosing)
        Unk78();
}

void StreamInstance::Unk6C()
{
    if (m_state != State_Waiting)
    {
        if (m_state == State_Ready)
            m_source.SetUnk130(1);
        if (m_source.GetReader())
            return;
        if (m_source.GetReader() && IsPlaying())
            return;
    }
    m_source.Open(this, m_stream);
    m_voice->SetSource(&m_source);
    SoundInstance::Unk6C();
    m_source.SetListener(m_voice);
}

void StreamInstance::StopNow()
{
    m_source.SetListener(NULL);
    SoundInstance::StopNow();
    Unk78();
}

bbool StreamInstance::IsFree()
{
    if (!m_isClosing && m_source.IsClosed())
        return GetFirstVoice() ? GetFirstVoice()->IsFree() : 1;
    return 0;
}

Voice* StreamInstance::GetVoice() { return m_voice; }

Voice* StreamInstance::GetFirstVoice() { return m_voice; }

void StreamInstance::Unk78()
{
    m_source.Unk0C(0);
    if (m_source.IsClosed())
    {
        m_source.Close();
        m_isClosing = 0;
    }
    else
        m_isClosing = 1;
}

void StreamInstance::PauseVoice()
{
    GetVoice()->Pause();
    m_source.SetListener(NULL);
}

void StreamInstance::ResumeVoice()
{
    GetVoice()->Resume();
    m_source.SetListener(m_voice);
}

}  // namespace engine

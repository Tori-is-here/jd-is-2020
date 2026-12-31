#include "SoundInstance.h"

#include "WiiVoice.h"

namespace engine {

VoiceInstance::VoiceInstance() : m_voice(NULL), m_isUsed(0) { m_voice = new (MemoryId_Sound) WiiVoice; }

VoiceInstance::~VoiceInstance()
{
    Close();
    delete m_voice;
}

bbool VoiceInstance::Open(void* data, const VoiceParams& params)
{
    SoundInstance::Open(data, params);
    m_voice->Unk5D64A0();
    bbool isOpen = m_voice->Open(data, params);
    if (isOpen)
        SoundOutput::Get()->m_mixer->Add(m_voice);
    return isOpen;
}

void VoiceInstance::Close() { SoundInstance::Close(); }

bbool VoiceInstance::IsFree() { return GetFirstVoice()->IsFree(); }

Voice* VoiceInstance::GetVoice() { return m_voice; }

Voice* VoiceInstance::GetFirstVoice() { return m_voice; }

void VoiceInstance::PauseVoice() { GetVoice()->Pause(); }

void VoiceInstance::ResumeVoice() { GetVoice()->Resume(); }

}  // namespace engine

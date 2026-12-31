#ifndef ENGINE_STREAM_INSTANCE_H
#define ENGINE_STREAM_INSTANCE_H

#include "SoundInstance.h"
#include "StreamResource.h"
#include "StreamSource.h"
#include "StreamVoice.h"

namespace engine {

// A sound that is read while it is played
class StreamInstance : public SoundInstance {
public:
    StreamInstance(u32 count);
    virtual ~StreamInstance();
    virtual void StopNow();
    virtual void Update(f32 seconds);
    virtual bbool IsTemporary() { return 1; }
    virtual Voice* GetVoice();
    virtual Voice* GetFirstVoice();
    virtual void PauseVoice();
    virtual void ResumeVoice();
    virtual bbool Open(void* data, const VoiceParams& params);
    virtual void Unk6C();
    virtual bbool IsFree();
    // Stops reading the file
    virtual void Unk78();
    virtual void Unk7C() {}

    StreamSource m_source;
    StreamVoice* m_voice;
    StreamResource* m_stream;
    bbool m_isClosing;
};

}  // namespace engine

#endif  // ENGINE_STREAM_INSTANCE_H

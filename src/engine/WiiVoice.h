#ifndef ENGINE_WII_VOICE_H
#define ENGINE_WII_VOICE_H

#include "SoundInstance.h"

namespace engine {

// The names in this file are guesses

class WiiVoice : public Voice {
public:
    WiiVoice();
    virtual ~WiiVoice();
    virtual void Unk0C();
    virtual void Unk10();
    virtual void Unk14();
    virtual void Unk18();
    virtual void Unk1C(bbool x);
    virtual void SetBus(SoundBus* x);
    virtual bool Open(void* data, const VoiceParams& params);
    virtual void Unk28();
    virtual bbool IsFree();
    virtual void Unk30();
    virtual void Start();
    virtual void Unk38();
    virtual void Unk3C();
    virtual void Unk40();
    virtual void Close();
    virtual void Pause();
    virtual void Resume();
    virtual bbool IsPlaying();
    virtual void SetPan(f32 x);

private:
    u32 m_unkB4;
};

class SoundMixer {
public:
    virtual ~SoundMixer();
    virtual void Add(Voice* x) = 0;
};

class SoundReaderFactory;

class SoundOutput {
public:
    // In bytes, for this many buffers
    u32 GetBufferSize(u32 kind, u32 count);
    // The same for sound that the game makes itself
    u32 GetSmallBufferSize(u32 count);
    static SoundOutput* Get();

    u32 m_unk0;
    SoundMixer* m_mixer;
    u8 m_unk8[0x1C];
    SoundReaderFactory* m_readerFactory;
};

}  // namespace engine

#endif  // ENGINE_WII_VOICE_H

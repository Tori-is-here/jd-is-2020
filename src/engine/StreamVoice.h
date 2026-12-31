#ifndef ENGINE_STREAM_VOICE_H
#define ENGINE_STREAM_VOICE_H

#include "BufferedSoundReader.h"
#include "SoundInstance.h"

namespace engine {


// The names in this file are guesses

// The functions of SourceVoice. In the game it has several other bases. From
// SetPan to UnkA4 are their tables of functions
class SourceVoiceBase : public Voice {
public:
    virtual ~SourceVoiceBase();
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
    virtual void Unk58();
    virtual void Unk5C();
    virtual void Unk60();
    virtual void Unk64();
    virtual void Unk68();
    virtual void Unk6C();
    virtual void SetPitch(f32 x);
    virtual void Unk74();
    virtual void Unk78();
    virtual void Unk7C();
    virtual void Unk80();
    virtual void Unk84();
    virtual void Unk88();
    virtual void Unk8C();
    virtual void Unk90();
    virtual void Unk94();
    virtual void Unk98();
    virtual void Unk9C();
    virtual void UnkA0();
    virtual void UnkA4();
    virtual void Allocate(u64 size);
    virtual void Free();
    virtual void UnkB0();
    virtual void UnkB4();
    virtual void UnkB8();
    virtual void UnkBC();
    virtual void SetSource(SoundSource* x);
    virtual void Update();
};

// A voice that gets its samples from a SoundSource
class SourceVoice : public SourceVoiceBase, public SoundReadListener {
public:
    SourceVoice(u32 channelCount);
    virtual ~SourceVoice();

    void SetOwner(void* x) { m_owner = x; }

private:
    u32 m_unkB8[2];
    void* m_owner;
    u32 m_unkC4;
    u64 m_unkC8[0x57];
};

// A voice that plays a stream
class StreamVoice : public SourceVoice {
public:
    StreamVoice(u32 channelCount);
    virtual ~StreamVoice();

private:
    u8 m_unk380[0x10];
};

// A voice that plays sound that the game makes itself
class GeneratedVoice : public SourceVoice {
public:
    GeneratedVoice(u32 channelCount);
    virtual ~GeneratedVoice();

private:
    u8 m_unk380[8];
};

}  // namespace engine

#endif  // ENGINE_STREAM_VOICE_H

#ifndef ENGINE_SOUND_STREAM_H
#define ENGINE_SOUND_STREAM_H

#include "EngineTypes.h"
#include "StringId.h"

namespace engine {

// The names in this file are guesses

// The same as in the header of a WAV file
struct WaveFormat {
    u16 m_type;
    u16 m_channelCount;
    u32 m_sampleRate;
    u32 m_bytesPerSecond;
    u16 m_frameSize;
    u16 m_bitsPerSample;
    u16 m_extraSize;
};

// Where to put sound that is read
struct SoundBuffer {
    u32 m_unk0;
    void* m_data;
    u64 m_frameCount;
};

// Converts between frames, which are the samples of all channels at a time, and
// bytes
class SoundFormat {
public:
    virtual ~SoundFormat() {}
    virtual const void* GetHeader(const void* type);
    virtual u32 GetHeaderSize(const void* type);
    virtual u32 GetSize(u32 frameCount);
    virtual u32 GetFrameCount(u32 size);
    virtual u32 GetRest(u32 frameCount, u32 size);
};

// Something that sound can be read from
class SoundSource {
public:
    SoundSource(u32 channelCount);
    virtual ~SoundSource();
    // Reads more, if it is played
    virtual void Unk0C(bbool isPlaying);
    virtual u64 Read(void* to, u64 size);
    virtual u64 Unk14();
    virtual u64 Unk18();
    virtual u64 Unk1C();
    virtual u64 GetPosition();
    virtual bbool Unk24();
    virtual bbool Unk28() { return 0; }
    virtual u64 GetSize(u64 frameCount);
    virtual void Unk30();
    virtual void Unk34();
    virtual bbool Unk38(u64 x);
    virtual u64 Unk3C(u64 frameCount, u64 offset);

protected:
    u32 m_unk4;
    u32 m_channelCount;
};

// Sound with samples of 16 bits that the game makes itself
class SoundStream : public SoundFormat, public SoundSource {
public:
    SoundStream(u32 channelCount);
    virtual ~SoundStream() {}
    virtual const void* GetHeader(const void* type);
    virtual u32 GetHeaderSize(const void* type);
    virtual u32 GetSize(u32 frameCount);
    virtual u32 GetFrameCount(u32 size);
    virtual u32 GetRest(u32 frameCount, u32 size);
    virtual void Unk0C(bbool isPlaying) {}
    virtual u64 Read(void* to, u64 size);
    virtual u64 Unk14();
    virtual u64 Unk18();
    virtual u64 Unk1C();
    virtual u64 GetPosition() { return m_position; }
    virtual bbool Unk24() { return 0; }
    virtual u64 GetSize(u64 frameCount);
    virtual void Unk30() {}
    virtual void Unk34() {}
    virtual bbool Unk38(u64 x);
    virtual u64 Unk3C(u64 frameCount, u64 offset);
    // How many bytes it has read
    virtual u64 Read(SoundBuffer& buffer) = 0;

protected:
    WaveFormat m_format;
    u64 m_position;
};

// Plays a stream
class SoundPlayer {
public:
    void Open(SoundStream* stream, StringId type);
    void Close();
    void Start();
    void Stop();
    void Pause();
    void Resume();

private:
    u8 m_unk0[0x14];
    StringId m_id;
};

class SoundPlayers {
public:
    // The one with this name, or NULL
    SoundPlayer* Find(StringId id);
};

// In seconds
f32 GetSoundTime();
// The opposite of SoundDecibels
f32 ToDecibels(f32 volume);

void CopySound(void* to, const void* from, u32 unk, u32 size);

}  // namespace engine

#endif  // ENGINE_SOUND_STREAM_H

#ifndef ENGINE_MUSIC_TRACK_STREAM_H
#define ENGINE_MUSIC_TRACK_STREAM_H

#include "BufferedSoundReader.h"
#include "SoundStream.h"

namespace engine {

class MusicTrackData;
class MusicTrackStart;
class SoundResource;
class StreamVoice;

// The names in this file are guesses

// Sound that is read from a file, with settings for each channel
class SoundFileSource : public SoundSource {
public:
    SoundFileSource(u32 channelCount);
    virtual ~SoundFileSource() {}
    virtual void Unk0C(bbool isPlaying) = 0;
    virtual u64 Read(void* to, u64 size) = 0;
    virtual u64 Unk14() = 0;
    virtual u64 Unk18() = 0;
    virtual u64 Unk1C() = 0;
    virtual u64 GetPosition() = 0;
    virtual u64 GetSize(u64 frameCount) = 0;
    virtual const void* GetHeader(u32 channel) = 0;
};

// Reads the music of a song. Its start may be in memory already
class MusicTrackStream : public SoundFileSource {
public:
    MusicTrackStream(u32 channelCount);
    virtual ~MusicTrackStream();
    virtual void Unk0C(bbool isPlaying);
    virtual u64 Read(void* to, u64 size);
    virtual u64 Unk14();
    virtual u64 Unk18();
    virtual u64 Unk1C();
    virtual u64 GetPosition();
    virtual Resource* Unk24() { return NULL; }
    virtual bbool Unk28();
    virtual u64 GetSize(u64 frameCount);
    virtual void Unk30() {}
    virtual void Unk34() {}
    virtual bbool Unk38(u64 x) { return 0; }
    virtual u64 Unk3C(u64 frameCount, u64 offset) { return 0; }
    virtual const void* GetHeader(u32 channel);

    void Reset();
    void Open(SoundResource* resource, StreamVoice* voice, u64 start, const MusicTrackData* data);
    void Close();
    bbool IsClosed();
    bbool IsEmpty();
    void SetListener(SoundReadListener* x) { m_reader.SetListener(x); }
    u32 GetChannelCount() const { return m_channelCount; }

private:
    u64 GetReadPosition();

    BufferedSoundReader m_reader;
    SoundFileReader m_fileReader;
    SoundPartReader m_partReader;
    StreamVoice* m_voice;
    u32 m_sampleCount;
    u64 m_startSample;
    SoundFile* m_file;
    const void* m_rightHeader;
    const void* m_leftHeader;
    u32 m_start;  // in the sound data
    u32 m_position;  // in what is in memory
    MusicTrackStart* m_memory;
    u32 m_size;
    bool m_hasSought;
    bool m_isOpen;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_STREAM_H

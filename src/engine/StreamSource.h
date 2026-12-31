#ifndef ENGINE_STREAM_SOURCE_H
#define ENGINE_STREAM_SOURCE_H

#include "MusicTrackStream.h"

namespace engine {

class StreamInstance;
class StreamResource;

// Reads a sound file while it is played. The names are guesses
class StreamSource : public SoundFileSource {
public:
    StreamSource(u32 channelCount);
    virtual ~StreamSource();
    virtual void Unk0C(bbool isPlaying);
    virtual u64 Read(void* to, u64 size);
    virtual u64 Unk14();
    virtual u64 Unk18();
    virtual u64 Unk1C();
    virtual u64 GetPosition();
    virtual Resource* Unk24();
    virtual bbool Unk28() { return 0; }
    virtual u64 GetSize(u64 frameCount) { return 0; }
    virtual void Unk30();
    virtual void Unk34();
    virtual bbool Unk38(u64 x) { return 0; }
    virtual u64 Unk3C(u64 frameCount, u64 offset) { return 0; }
    virtual const void* GetHeader(u32 channel);

    void Open(StreamInstance* sound, StreamResource* resource);
    void Close();
    bbool IsClosed();
    void SetListener(SoundReadListener* x);
    SoundReader* GetReader() const { return m_reader.GetReader(); }
    void SetUnk130(bbool x) { m_unk130 = x; }

private:
    StreamResource* m_resource;
    BufferedSoundReader m_reader;
    SoundFileReader m_fileReader;
    SoundPartReader m_partReader;
    u32 m_unk128;
    bbool m_loops;
    bbool m_unk130;
    const void* m_rightHeader;
    const void* m_leftHeader;
};

}  // namespace engine

#endif  // ENGINE_STREAM_SOURCE_H

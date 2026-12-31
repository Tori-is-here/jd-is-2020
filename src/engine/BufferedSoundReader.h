#ifndef ENGINE_BUFFERED_SOUND_READER_H
#define ENGINE_BUFFERED_SOUND_READER_H

#include "SoundFile.h"

namespace engine {

class Resource;
class SoundReadThread;

// Is told what happens to what a voice reads. The names are guesses
class SoundReadListener {
public:
    virtual ~SoundReadListener();
    virtual void Unk0C();
    virtual void Unk10();
};

// Reads from another reader before the bytes are needed. The names are guesses
class BufferedSoundReader : public SoundReader {
public:
    BufferedSoundReader();
    virtual ~BufferedSoundReader();
    virtual u64 Read(void* to, u64 size);
    virtual void Close();
    virtual s64 Seek(s64 offset, u32 origin);
    virtual u64 GetPosition();
    virtual u64 GetSize();

    bbool Init(u64 bufferSize);
    // The start of what it reads may be in memory already
    void Open(void* data, u64 size, SoundReader* reader, Resource* owner);
    // Starts again
    void Rewind();
    // Waits until nothing is read any more
    void Reset();
    void Update(bbool isPlaying);
    bbool IsClosed();
    bbool IsEmpty();
    bbool HasData();
    void SetListener(SoundReadListener* x);
    void SetThread(SoundReadThread* x);

    SoundReader* GetReader() const { return m_reader; }

private:
    u64 m_unk8[0x12];
    u64 m_startSize;
    void* m_start;
    SoundReader* m_reader;
    Resource* m_owner;
    u32 m_unkAC;
    SoundReadListener* m_listener;
    u32 m_unkB4;
    bool m_unkB8[8];
};

// Reads a part of another reader
class SoundPartReader : public SoundReader {
public:
    SoundPartReader();
    virtual ~SoundPartReader();
    virtual u64 Read(void* to, u64 size);
    virtual s64 Seek(s64 offset, u32 origin);
    virtual u64 GetPosition();
    virtual u64 GetSize();

    void Open(SoundReader* reader, u64 start, u64 size);

private:
    SoundReader* m_reader;
    u64 m_start;
    u64 m_size;
};

}  // namespace engine

#endif  // ENGINE_BUFFERED_SOUND_READER_H

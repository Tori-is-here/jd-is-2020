#ifndef ENGINE_BUFFERED_SOUND_READER_H
#define ENGINE_BUFFERED_SOUND_READER_H

#include "SoundFile.h"

namespace engine {

class SoundReadThread;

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
    void Open(u32 unk, u64 start, SoundReader* reader, u32 unk2);
    // Waits until nothing is read any more
    void Reset();
    void Update(bbool isPlaying);
    bbool IsClosed();
    bbool IsEmpty();
    bbool HasData();
    void SetUrgent(bbool x);
    void SetThread(SoundReadThread* x);

private:
    u64 m_unk8[0x17];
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

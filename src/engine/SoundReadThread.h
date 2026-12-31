#ifndef ENGINE_SOUND_READ_THREAD_H
#define ENGINE_SOUND_READ_THREAD_H

#include "SoundFile.h"

namespace engine {

// The names in this file are guesses

// What the thread was asked to do
class SoundReadRequest {
public:
    bbool IsDone() const { return m_state == State_Done; }
    u64 GetReadSize() const { return m_readSize; }

private:
    enum State {
        State_None,
        State_Waiting,
        State_Done
    };

    u8 m_unk0[0x20];
    u64 m_readSize;
    u32 m_unk28;
    State m_state;
};

// Reads sound data while the game goes on
class SoundReadThread {
public:
    SoundReadRequest* Read(SoundReader* reader, u64 position, u64 size, void* to, u32 unk);
    SoundReadRequest* Close(SoundReader* reader);
    // When the result isn't needed any more
    void Free(SoundReadRequest* request);
};

}  // namespace engine

#endif  // ENGINE_SOUND_READ_THREAD_H

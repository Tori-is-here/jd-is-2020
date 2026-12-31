#ifndef ENGINE_SOUND_PLATFORM_H
#define ENGINE_SOUND_PLATFORM_H

#include "Singleton.h"

namespace engine {

// The names in this file are guesses

// What the memory of the sound engine is for
enum SoundMemoryKind {
    SoundMemoryKind_Streams = 1,
    SoundMemoryKind_Unk3 = 3
};

// What the sound engine needs from the game
class SoundHost {
public:
    virtual ~SoundHost() {}
    virtual void* Allocate(u64 size, s32 kind) = 0;
    virtual void Free(void* p) = 0;
    virtual void* AllocateAligned(u64 size, u64 alignment, s32 kind) = 0;
    virtual void FreeAligned(void* p) = 0;
    // Memory that the console's sound hardware can read
    virtual void* AllocateForHardware(u64 size, s32 kind) = 0;
    virtual void FreeForHardware(void* p) = 0;
    virtual u64 Unk24() = 0;
    virtual void Copy(void* to, const void* from, u64 size) = 0;
    virtual void Clear(void* p, u64 size) = 0;
    virtual s64 Compare(const void* a, const void* b, u64 size) = 0;
};

class SoundPlatform : public Singleton<SoundPlatform>, public SoundHost {
public:
    virtual void* Allocate(u64 size, s32 kind);
    virtual void Free(void* p);
    virtual void* AllocateAligned(u64 size, u64 alignment, s32 kind);
    virtual void FreeAligned(void* p);
    virtual void* AllocateForHardware(u64 size, s32 kind);
    virtual void FreeForHardware(void* p);
    virtual u64 Unk24() { return 0; }
    virtual void Copy(void* to, const void* from, u64 size);
    virtual void Clear(void* p, u64 size);
    virtual s64 Compare(const void* a, const void* b, u64 size);
};

}  // namespace engine

#endif  // ENGINE_SOUND_PLATFORM_H

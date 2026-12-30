#include "Memory.h"
#include "VideoSystem.h"

namespace engine {

// The game never sets this
static bool s_usesOtherMemory;

static inline u32 GetMemoryId(int tag)
{
    if (s_usesOtherMemory)
        return MemoryId_VideoOther;
    switch (tag)
    {
    case videodecoder::MemoryTag_Codec:
        return MemoryId_VideoCodec;
    case videodecoder::MemoryTag_Parser:
        return MemoryId_VideoParser;
    case videodecoder::MemoryTag_Buffer:
        return MemoryId_VideoBuffer;
    default:
        return MemoryId_Video;
    }
}

void* VideoMemory::Alloc(size_t size, unsigned int alignment, const char*, int, int tag)
{
    return AllocateAligned(size, alignment, GetMemoryId(tag), 0);
}

void* VideoMemory::Realloc(void* ptr, size_t size, unsigned int alignment, const char*, int)
{
    return ReallocateAligned(ptr, size, alignment);
}

void VideoMemory::Free(void* ptr, const char*, int)
{
    FreeAligned(ptr);
}

__declspec(weak) unsigned int VideoMemory::GetDefaultAlignment()
{
    return 8;
}

}  // namespace engine

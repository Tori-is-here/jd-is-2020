#ifndef VIDEODECODER_MEMORY_H
#define VIDEODECODER_MEMORY_H

#include <stddef.h>

namespace videodecoder {

// What an allocation is for
enum MemoryTag {
    MemoryTag_Cache = 5,
    MemoryTag_Codec = 7,
    MemoryTag_Parser = 8
};

unsigned int GetDefaultAlignment();

void* Alloc(size_t size, unsigned int alignment, const char* file, int line, int tag);
void* Realloc(void* ptr, size_t size, unsigned int alignment, const char* file, int line);
void Free(void* ptr, const char* file, int line);

}  // namespace videodecoder

#endif

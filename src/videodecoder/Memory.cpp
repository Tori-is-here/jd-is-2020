#include "Memory.h"

namespace videodecoder {

MemoryManager* g_memoryManager;

void* Alloc(size_t size, unsigned int alignment, const char* file, int line, int tag)
{
    return g_memoryManager->Alloc(size, alignment, file, line, tag);
}

void* Realloc(void* ptr, size_t size, unsigned int alignment, const char* file, int line)
{
    return g_memoryManager->Realloc(ptr, size, alignment, file, line);
}

void Free(void* ptr, const char* file, int line)
{
    g_memoryManager->Free(ptr, file, line);
}

}  // namespace videodecoder

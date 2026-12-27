#include "Decoder_WebM_Memory.h"

#include "Memory.h"
#include "mkvparser.hpp"
#include "vpx_mem/vpx_mem.h"

#include <string.h>

namespace videodecoder {

static void* VpxMemcpy(void* dst, const void* src, size_t size)
{
    return memcpy(dst, src, size);
}

static void* VpxMemset(void* dst, int value, size_t size)
{
    return memset(dst, value, size);
}

static void* VpxMemmove(void* dst, const void* src, size_t size)
{
    return memmove(dst, src, size);
}

// Memory functions for the codec





static void* VpxMalloc(size_t size)
{
    return Alloc(size, GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Codec);
}

static void* VpxCalloc(size_t count, size_t size)
{
    size_t total = count * size;
    void* ptr = VpxMalloc(total);
    memset(ptr, 0, total);
    return ptr;
}

static void* VpxRealloc(void* ptr, size_t size)
{
    if (ptr == NULL)
        return VpxMalloc(size);

    return Realloc(ptr, size, GetDefaultAlignment(), __FILE__, __LINE__);
}

static void VpxFree(void* ptr)
{
    Free(ptr, __FILE__, __LINE__);
}

// For the parser
static void* MkvAlloc(unsigned long size)
{
    return Alloc(size, GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Parser);
}

static void MkvFree(void* ptr)
{
    Free(ptr, __FILE__, __LINE__);
}

void InitWebMMemory()
{
    vpx_mem_set_functions(VpxMalloc, VpxCalloc, VpxRealloc, VpxFree, VpxMemcpy, VpxMemset, VpxMemmove);
    mkvparser::SetMemoryFunctions(MkvAlloc, MkvFree);
}

void ShutdownWebMMemory()
{
    mkvparser::ResetMemoryFunctions();
    vpx_mem_unset_functions();
}

}  // namespace videodecoder

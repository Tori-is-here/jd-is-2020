#include "Memory.h"

namespace engine {

static void* DefaultAllocate(size_t size);
static void* DefaultAllocateId(size_t size, u32 id);
static void* DefaultAllocateAligned(size_t size, u32 alignment);
static void* DefaultAllocateAlignedId(size_t size, u32 alignment, u32 id, u32 unk);
static void* DefaultReallocateAligned(void* p, size_t size, u32 alignment);
static void DefaultFreeAligned(void* p);

static ReallocateCallback s_reallocate = realloc;
static AllocateCallback s_allocate = DefaultAllocate;
static AllocateIdCallback s_allocateId = DefaultAllocateId;
static FreeCallback s_free = free;
static AllocateAlignedCallback s_allocateAligned = DefaultAllocateAligned;
static AllocateAlignedIdCallback s_allocateAlignedId = DefaultAllocateAlignedId;
static ReallocateAlignedCallback s_reallocateAligned = DefaultReallocateAligned;
static FreeCallback s_freeAligned = DefaultFreeAligned;

// How many times a callback was set
static u32 s_callbackCount;

}  // namespace engine

void* operator new(size_t size)
{
    return engine::Allocate(size, 1);
}

void* operator new[](size_t size)
{
    return engine::Allocate(size, 1);
}

void* operator new(size_t size, engine::MemoryId id)
{
    return engine::Allocate(size, id);
}

void* operator new[](size_t size, engine::MemoryId id)
{
    return engine::Allocate(size, id);
}

void* operator new(size_t size, engine::MemoryId id, u32 alignment)
{
    return engine::AllocateAligned(size, alignment, id, 0);
}

void operator delete(void* p)
{
    if (p)
        engine::Free(p);
}

void operator delete[](void* p)
{
    if (p)
        engine::Free(p);
}

extern "C" void* realloc(void* p, size_t size)
{
    return engine::MemoryManager::s_instance->Reallocate(p, size, 0);
}

namespace engine {

static void* DefaultAllocate(size_t size)
{
    return MemoryManager::s_instance->Allocate(size, 0, MemoryManager::GetHeap(size, 1));
}

static void* DefaultAllocateId(size_t size, u32 id)
{
    return MemoryManager::s_instance->Allocate(size, 0, MemoryManager::GetHeap(size, id));
}

inline size_t GetSmaller(const size_t& a, const size_t& b) { return b < a ? b : a; }

// In front of the aligned memory are its size and where the allocated memory starts
struct AlignedHeader {
    size_t m_size;
    void* m_memory;
};

inline void* AllocateWithHeader(size_t size, u32 alignment, u32 id) ALWAYS_INLINE;
inline void* AllocateWithHeader(size_t size, u32 alignment, u32 id)
{
    if (alignment & (alignment - 1))
        return NULL;

    u32 offset = alignment + sizeof(AlignedHeader) - 1;
    void* memory = Allocate(offset + size, id);
    if (memory == NULL)
        return NULL;

    AlignedHeader* p = reinterpret_cast<AlignedHeader*>((reinterpret_cast<u32>(memory) + offset) & ~(alignment - 1));
    p[-1].m_memory = memory;
    p[-1].m_size = size;
    return p;
}

inline void FreeWithHeader(void* p) ALWAYS_INLINE;
inline void FreeWithHeader(void* p)
{
    if (p)
        Free(static_cast<AlignedHeader*>(p)[-1].m_memory);
}

static void* DefaultAllocateAligned(size_t size, u32 alignment)
{
    void* p = AllocateWithHeader(size, alignment, 1);
    return p;
}

static void* DefaultAllocateAlignedId(size_t size, u32 alignment, u32 id, u32 unk)
{
    if (alignment & (alignment - 1))
        return NULL;

    u32 offset = alignment + sizeof(AlignedHeader) - 1;
    void* memory = Allocate(offset + size, id);
    if (memory == NULL)
        return NULL;

    AlignedHeader* p = reinterpret_cast<AlignedHeader*>((reinterpret_cast<u32>(memory) + offset) & ~(alignment - 1));
    p[-1].m_memory = memory;
    p[-1].m_size = size;
    return p;
}

static void* DefaultReallocateAligned(void* p, size_t size, u32 alignment)
{
    void* to = AllocateWithHeader(size, alignment, 1);
    size_t oldSize;
    CopyMemory(&oldSize, static_cast<AlignedHeader*>(p) - 1, sizeof(oldSize));
    CopyMemory(to, p, GetSmaller(oldSize, size));
    FreeWithHeader(p);
    return to;
}

static void DefaultFreeAligned(void* p)
{
    FreeWithHeader(p);
}

void SetReallocateCallback(ReallocateCallback callback)
{
    s_reallocate = callback;
    s_callbackCount++;
}

void SetAllocateAlignedCallback(AllocateAlignedCallback callback)
{
    s_allocateAligned = callback;
    s_callbackCount++;
}

void SetAllocateAlignedIdCallback(AllocateAlignedIdCallback callback)
{
    s_allocateAlignedId = callback;
    s_callbackCount++;
}

void SetReallocateAlignedCallback(ReallocateAlignedCallback callback)
{
    s_reallocateAligned = callback;
    s_callbackCount++;
}

void SetFreeAlignedCallback(FreeCallback callback)
{
    s_freeAligned = callback;
    s_callbackCount++;
}

void* Allocate(size_t size)
{
    return s_allocate(size);
}

void* Allocate(size_t size, u32 id)
{
    return s_allocateId(size, id);
}

void Free(void* p)
{
    s_free(p);
}

void* AllocateAligned(size_t size, u32 alignment)
{
    return s_allocateAligned(size, alignment);
}

void* AllocateAligned(size_t size, u32 alignment, u32 id, u32 unk)
{
    return s_allocateAlignedId(size, alignment, id, unk);
}

void* ReallocateAligned(void* p, size_t size, u32 alignment)
{
    return s_reallocateAligned(p, size, alignment);
}

void FreeAligned(void* p)
{
    s_freeAligned(p);
}

}  // namespace engine

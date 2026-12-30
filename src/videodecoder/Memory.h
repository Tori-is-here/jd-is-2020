#ifndef VIDEODECODER_MEMORY_H
#define VIDEODECODER_MEMORY_H

#include <limits>
#include <new>
#include <stddef.h>

namespace videodecoder {

// What an allocation is for
enum MemoryTag {
    MemoryTag_Facade = 1,
    MemoryTag_VideoClip = 2,
    MemoryTag_Decoder = 3,
    MemoryTag_Container = 4,
    MemoryTag_Cache = 5,
    MemoryTag_Buffer = 6,
    MemoryTag_Codec = 7,
    MemoryTag_Parser = 8,
    MemoryTag_Consumer = 9
};

class MemoryManager {
public:
    virtual ~MemoryManager() {}
    virtual void* Alloc(size_t size, unsigned int alignment, const char* file, int line, int tag) = 0;
    virtual void* Realloc(void* ptr, size_t size, unsigned int alignment, const char* file, int line) = 0;
    virtual void Free(void* ptr, const char* file, int line) = 0;
    virtual unsigned int GetDefaultAlignment() = 0;
};

extern MemoryManager* g_memoryManager;

void* Alloc(size_t size, unsigned int alignment, const char* file, int line, int tag);
void* Realloc(void* ptr, size_t size, unsigned int alignment, const char* file, int line);
void Free(void* ptr, const char* file, int line);

inline unsigned int GetDefaultAlignment()
{
    return g_memoryManager->GetDefaultAlignment();
}


















// The memory functions that containers use
struct ContainerMemory {
    static void* Alloc(size_t size, int tag)
    {
        return videodecoder::Alloc(size, GetDefaultAlignment(), __FILE__, __LINE__, tag);
    }


    static void Free(void* ptr)
    {
        videodecoder::Free(ptr, __FILE__, __LINE__);
    }
};

// Allocates a container's memory
template <class T, int Tag = MemoryTag_Container>
class Allocator {
public:
    template <class U> struct rebind { typedef Allocator<U, Tag> other; };

    Allocator() {}
    template <class U>
    Allocator(const Allocator<U, Tag>&) {}


    size_t max_size() const
    {
        size_t bytes = std::numeric_limits<size_t>::max();
        return bytes / sizeof(T);
    }

    T* allocate(size_t n) { return static_cast<T*>(ContainerMemory::Alloc(n * sizeof(T), Tag)); }

    void deallocate(T* p, size_t)
    {
        void* data = p;
        if (data)
            ContainerMemory::Free(data);
    }

    void construct(T* p, const T& x) { new (p) T(x); }
    void destroy(T* p) { p->~T(); }
};

// Destroys an object made with new and Alloc
template <class T>
inline void Delete(T* p, const char* file, int line)
{
    if (p) {
        p->~T();
        Free(p, file, line);
    }
}

}  // namespace videodecoder

#endif

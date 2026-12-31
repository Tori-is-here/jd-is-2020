#ifndef ENGINE_STD_ALLOCATOR_H
#define ENGINE_STD_ALLOCATOR_H

#include "EngineTypes.h"

namespace engine {

// Lets the classes of the compiler's library use the engine's memory
class StdAllocator {
public:
    void* allocate(size_t size) { return Allocate(size, MemoryId_Std); }
    void deallocate(void* p) ALWAYS_INLINE { Free(p); }
};

}  // namespace engine

#endif  // ENGINE_STD_ALLOCATOR_H

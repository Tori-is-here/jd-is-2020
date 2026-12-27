#ifndef ENGINE_ENGINE_TYPES_H
#define ENGINE_ENGINE_TYPES_H

#include <revolution/types.h>

// The engine is compiled so that no other function is inlined
#define ALWAYS_INLINE __attribute__((always_inline))

namespace engine {

void CopyMemory(void* to, const void* from, size_t size);
void FillMemory(void* to, int value, size_t size);

// The engine's own boolean, as large as a register
typedef s32 bbool;

// What the memory is for, given to operator new
enum MemoryId {
    MemoryId_Default = 10,
    MemoryId_Game = 18,
    MemoryId_World = 23
};

void* Allocate(size_t size, u32 id);
void* AllocateArray(size_t size, u32 id);
void Free(void* p);

}  // namespace engine

inline void* operator new(size_t, void* p) ALWAYS_INLINE;
inline void* operator new(size_t, void* p) { return p; }
void* operator new(size_t size, engine::MemoryId id);

#endif  // ENGINE_ENGINE_TYPES_H

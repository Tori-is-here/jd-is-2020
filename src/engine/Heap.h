#ifndef ENGINE_HEAP_H
#define ENGINE_HEAP_H

#include "EngineTypes.h"

namespace engine {

// Divides a piece of the console's memory into blocks
class Heap {
public:
    Heap() {}
    ~Heap() {}

    void Init(u32 size, void* start, bbool unk);
    void Shutdown();

    void* Allocate(u32 size, u32 alignment);
    void* Reallocate(void* p, u32 size, u32 alignment, u32 unk);
    void Free(void* p);
    u32 GetSize(void* p) const;

    bbool Contains(const void* p) const { return p >= m_start && p < m_end; }

private:
    u8* m_start;
    u32 m_unk4;
    u8* m_end;
    u8 m_unkC[0x151C];
};

}  // namespace engine

#endif  // ENGINE_HEAP_H

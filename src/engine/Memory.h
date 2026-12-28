#ifndef ENGINE_MEMORY_H
#define ENGINE_MEMORY_H

#include "Heap.h"
#include "Thread.h"

#include <revolution/os.h>

namespace engine {

class Memory {
public:
    static void Copy(void* to, const void* from, size_t size) { CopyMemory(to, from, size); }
};

// The game's heaps
class MemoryManager {
public:
    // Which heaps the memory may come from
    enum {
        Heaps_Mem1 = 1 << 0,
        Heaps_Mem2 = 1 << 1,
        Heaps_NoOther = 1 << 2,  // fails if the heap is full
        Heaps_Unk8 = 1 << 3,
        Heaps_Extra1 = 1 << 6,
        Heaps_Extra0 = 1 << 7,
        Heaps_Mem1Small = 1 << 8,
        Heaps_Mem2Small = 1 << 9,
        Heaps_Mem2Large = 1 << 10
    };

    static void Create();
    static void Destroy();
    static MemoryManager* Get() ALWAYS_INLINE { return s_instance; }

    static u32 GetHeap(size_t size, s32 id);

    void* Allocate(size_t size, u32 alignment, u32 heaps);
    void* Reallocate(void* p, size_t size) { return Reallocate(p, size, 0); }
    void* Reallocate(void* p, size_t size, u32 alignment);
    void Free(void* p);

    void OnThreadStart();
    void OnThreadEnd();
    void SetUnk998(bbool x);
    bbool IsUnk998() const;

    // Where the thread's next allocations come from
    void PushHeaps(u32 heaps) { GetStack().Push(heaps); }
    void PopHeaps() { GetStack().Pop(); }
    u32 GetHeaps() { return GetStack().m_heaps; }

    static MemoryManager* s_instance;

private:
    enum {
        Heap_Mem1,
        Heap_Mem1Small,
        Heap_Mem2,
        Heap_Mem2Small,
        Heap_Mem2Large,
        Heap_Count
    };

    static const u32 c_none = 0xFFFFFFFF;
    static const u32 c_extraCount = 2;
    static const u32 c_startThread = 45;  // before the threads have values

    struct HeapStack {
        void Push(u32 heaps)
        {
            m_heaps = heaps;
            m_stack[++m_top] = heaps;
        }
        void Pop()
        {
            if (m_top == 0) {
                m_heaps = 0;
                m_top = -1;
            } else
                m_heaps = m_stack[--m_top];
        }

        u32 m_stack[8];
        s32 m_top;
        u32 m_heaps;
        bbool m_used;
    };

    HeapStack& GetStack()
    {
        if (!ThreadLocal::HasValues())
            return m_stacks[c_startThread];
        return m_stacks[m_thread.Get()];
    }

    static u32 GetFirstHeap(u32 heaps, u32 other)
    {
        if (heaps & Heaps_Mem1)
            return Heap_Mem1;
        if (heaps & Heaps_Mem1Small)
            return Heap_Mem1Small;
        if (heaps & Heaps_Mem2)
            return Heap_Mem2;
        if (heaps & Heaps_Mem2Small)
            return Heap_Mem2Small;
        return heaps & Heaps_Mem2Large ? Heap_Mem2Large : other;
    }

    void Init();
    void Shutdown();
    void* AllocateOther(size_t size, u32 alignment, u32 heap, u32& used);
    void Copy(void* from, void* to, Heap* fromHeap, Heap* toHeap);
    u32 FindHeap(const void* p) const;
    u32 FindExtraHeap(const void* p) const
    {
        for (u32 i = 0; i < c_extraCount; ++i) {
            if (m_extraHeaps[i] && m_extraHeaps[i]->Contains(p))
                return i;
        }
        return c_none;
    }

    static const u32 c_otherHeaps[Heap_Count][4];
    static MemoryManager s_object;

    Heap* m_extraHeaps[c_extraCount];
    Mutex m_mutex;
    HeapStack m_stacks[ThreadInfo::c_count];
    ThreadLocal m_thread;
    ThreadLocal m_unk998;
    u32 m_unk99C;
    u32 m_unk9A0;
    Heap m_heaps[Heap_Count];
};

typedef void* (*AllocateCallback)(size_t size);
typedef void* (*AllocateIdCallback)(size_t size, u32 id);
typedef void* (*ReallocateCallback)(void* p, size_t size);
typedef void (*FreeCallback)(void* p);
typedef void* (*AllocateAlignedCallback)(size_t size, u32 alignment);
typedef void* (*AllocateAlignedIdCallback)(size_t size, u32 alignment, u32 id, u32 unk);
typedef void* (*ReallocateAlignedCallback)(void* p, size_t size, u32 alignment);

void SetReallocateCallback(ReallocateCallback callback);
void SetAllocateAlignedCallback(AllocateAlignedCallback callback);
void SetAllocateAlignedIdCallback(AllocateAlignedIdCallback callback);
void SetReallocateAlignedCallback(ReallocateAlignedCallback callback);
void SetFreeAlignedCallback(FreeCallback callback);

}  // namespace engine

extern "C" void* realloc(void* p, size_t size);

extern "C" inline void free(void* p)
{
    engine::MemoryManager::Get()->Free(p);
}

namespace engine {

// Gets the memory ready before the objects of other files are made
class MemoryStartup {
public:
    MemoryStartup()
    {
        ThreadLocalStorage::Create();
        CreateManager();
    }
    ~MemoryStartup()
    {
        MemoryManager::Destroy();
        ThreadLocalStorage::Destroy();
    }

private:
    static void CreateManager()
    {
        MemoryManager::Create();
        SetReallocateCallback(Reallocate);
        SetAllocateAlignedCallback(AllocateAligned);
        SetAllocateAlignedIdCallback(AllocateAlignedId);
        SetReallocateAlignedCallback(ReallocateAligned);
        SetFreeAlignedCallback(free);
    }

    static void* Reallocate(void* p, size_t size) { return MemoryManager::Get()->Reallocate(p, size); }
    static void* AllocateAligned(size_t size, u32 alignment) { return AllocateAlignedId(size, alignment, 1, 0); }
    static void* AllocateAlignedId(size_t size, u32 alignment, u32 id, u32 unk)
    {
        return MemoryManager::Get()->Allocate(size, alignment, MemoryManager::GetHeap(size, id));
    }
    static void* ReallocateAligned(void* p, size_t size, u32 alignment) { return MemoryManager::Get()->Reallocate(p, size, alignment); }
};

}  // namespace engine

#endif  // ENGINE_MEMORY_H

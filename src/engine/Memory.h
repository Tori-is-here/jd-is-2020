#ifndef ENGINE_MEMORY_H
#define ENGINE_MEMORY_H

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
    static void Create();
    static void Destroy();
    static MemoryManager* Get() ALWAYS_INLINE { return s_instance; }

    // Which heaps the memory may come from
    static u32 GetHeap(size_t size, u32 id);

    void* Allocate(size_t size, u32 alignment, u32 heap);
    void* Reallocate(void* p, size_t size) { return Reallocate(p, size, 0); }
    void* Reallocate(void* p, size_t size, u32 alignment);
    void Free(void* p);

    void OnThreadStart();
    void OnThreadEnd();

    // What the thread's next allocations are for
    void PushId(u32 id) { GetIds().Push(id); }
    void PopId() { GetIds().Pop(); }

    static MemoryManager* s_instance;

private:
    struct IdStack {
        void Push(u32 id)
        {
            m_id = id;
            m_ids[++m_top] = id;
        }
        void Pop()
        {
            if (m_top == 0) {
                m_id = 0;
                m_top = -1;
            } else
                m_id = m_ids[--m_top];
        }

        u32 m_ids[8];
        s32 m_top;
        u32 m_id;
        u32 m_unk28;
    };

    IdStack& GetIds()
    {
        if (!ThreadLocal::HasValues())
            return m_startIds;
        return m_ids[m_thread.Get()];
    }

    u8 m_unk0[0x20];
    IdStack m_ids[45];
    IdStack m_startIds;  // before the threads have values
    u8 m_unk808[0x18C];
    ThreadLocal m_thread;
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

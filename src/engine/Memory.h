#ifndef ENGINE_MEMORY_H
#define ENGINE_MEMORY_H

#include "EngineTypes.h"

#include <revolution/os.h>

namespace engine {

class Memory {
public:
    static void Copy(void* to, const void* from, size_t size) { CopyMemory(to, from, size); }
};

// The values of each thread
class ThreadLocalStorage {
public:
    static void Create()
    {
        if (!s_instance)
        {
            s_instance = &s_object;
            s_instance->Init();
        }
    }
    static void Destroy()
    {
        if (s_instance)
        {
            s_object.Shutdown();
            s_instance = NULL;
        }
    }

private:
    void Init()
    {
        FillMemory(m_unk18, 0, sizeof(m_unk18));
        FillMemory(m_values, 0, sizeof(m_values));
        OSSetThreadSpecific(0, m_values);
        InitLock();
    }
    void Shutdown();
    void InitLock();

    u8 m_unk0[0x18];
    u8 m_unk18[0x50];
    u32 m_values[20];

    static ThreadLocalStorage s_object;
    static ThreadLocalStorage* s_instance;
};

// The game's heaps
class MemoryManager {
public:
    static void Create();
    static void Destroy();
    static MemoryManager* Get() ALWAYS_INLINE { return s_instance; }

    static u32 GetId(void* p, u32 id);

    void* Allocate(size_t size, u32 id) { return Allocate(size, id, 0); }
    void* Allocate(size_t size, u32 id, u32 alignment);
    void* Reallocate(void* p, size_t size, u32 id);
    void Free(void* p);

    static MemoryManager* s_instance;
};

typedef void* (*AllocateCallback)(size_t size, u32 id);
typedef void* (*ReallocateCallback)(void* p, size_t size);
typedef void* (*ReallocateIdCallback)(void* p, size_t size, u32 id, u32 unk);
typedef void* (*AllocateAlignedCallback)(size_t size, u32 id, u32 alignment);
typedef void (*FreeCallback)(void* p);

void SetAllocateCallback(AllocateCallback callback);
void SetReallocateCallback(ReallocateCallback callback);
void SetReallocateIdCallback(ReallocateIdCallback callback);
void SetAllocateAlignedCallback(AllocateAlignedCallback callback);
void SetFreeCallback(FreeCallback callback);

}  // namespace engine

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
        SetAllocateCallback(Allocate);
        SetReallocateCallback(Reallocate);
        SetReallocateIdCallback(ReallocateId);
        SetAllocateAlignedCallback(AllocateAligned);
        SetFreeCallback(free);
    }

    static void* Allocate(size_t size, u32 id) { return MemoryManager::Get()->Allocate(size, id); }
    static void* Reallocate(void* p, size_t size) { return ReallocateId(p, size, 1, 0); }
    static void* ReallocateId(void* p, size_t size, u32 id, u32 unk)
    {
        return MemoryManager::Get()->Reallocate(p, size, MemoryManager::GetId(p, id));
    }
    static void* AllocateAligned(size_t size, u32 id, u32 alignment) { return MemoryManager::Get()->Allocate(size, id, alignment); }
};

}  // namespace engine

#endif  // ENGINE_MEMORY_H

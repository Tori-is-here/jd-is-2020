#include "SoundPlatform.h"
#include "Engine.h"
#include "Memory.h"
#include "SoundStream.h"
#include "SoundThread.h"
#include "ThreadManager.h"

namespace engine {

void* SoundPlatform::Allocate(u64 size, s32 kind)
{
    switch (kind)
    {
    case SoundMemoryKind_Unk3:
        return ::operator new(size, MemoryId_Unk14);
    case SoundMemoryKind_Streams:
        return ::operator new(size, MemoryId_VideoSound);
    default:
        return ::operator new(size, MemoryId_Sound);
    }
}

void SoundPlatform::Free(void* p) { ::operator delete(p); }

void* SoundPlatform::AllocateAligned(u64 size, u64 alignment, s32 kind)
{
    switch (kind)
    {
    case SoundMemoryKind_Unk3:
        return engine::AllocateAligned(size, alignment, MemoryId_Unk14, 0);
    case SoundMemoryKind_Streams:
        return engine::AllocateAligned(size, alignment, MemoryId_VideoSound, 0);
    default:
        return engine::AllocateAligned(size, alignment, MemoryId_Sound, 0);
    }
}

void SoundPlatform::FreeAligned(void* p) { engine::FreeAligned(p); }

void* SoundPlatform::AllocateForHardware(u64 size, s32 kind)
{
    void* result;
    MemoryManager::Get()->PushHeaps(MemoryManager::Heaps_Mem2);
    switch (kind)
    {
    case SoundMemoryKind_Unk3:
        result = engine::AllocateAligned(size, 32, MemoryId_Unk14, 0);
        break;
    case SoundMemoryKind_Streams:
        result = engine::AllocateAligned(size, 32, MemoryId_VideoSound, 0);
        break;
    default:
        result = engine::AllocateAligned(size, 32, MemoryId_Sound, 0);
        break;
    }
    MemoryManager::Get()->PopHeaps();
    return result;
}

void SoundPlatform::FreeForHardware(void* p) { engine::FreeAligned(p); }

void SoundPlatform::Copy(void* to, const void* from, u64 size) { CopyMemory(to, from, size); }

void SoundPlatform::Clear(void* p, u64 size) { FillMemory(p, 0, size); }

s64 SoundPlatform::Compare(const void* a, const void* b, u64 size) { return memcmp(a, b, size); }

f32 GetSoundTime()
{
    static const OSTime s_start = OSGetTime();
    u64 time = OSTicksToMicroseconds(OSGetTime() - s_start);
    return f32(time) / 1000000.0f;
}

void RunSoundWorker(SoundWorker* worker);

static u32 RunThread(void* argument)
{
    RunSoundWorker(static_cast<SoundWorker*>(argument));
    return 0;
}

void RunSoundWorker(SoundWorker* worker) { worker->Run(); }

bbool StartSoundWorker(SoundWorker* worker)
{
    u32 thread = 0;
    switch (worker->GetId())
    {
    case SoundWorker::Id_1000:
        thread = 1;
        break;
    case SoundWorker::Id_1001:
        thread = 2;
        break;
    case SoundWorker::Id_1002:
        thread = 3;
        break;
    }
    return GetThreadManager()->Create(RunThread, worker, &g_threadInfo[thread]) != NULL;
}

void SleepSound(u32 milliseconds) { OSSleepTicks(OSMillisecondsToTicks(OSTime(milliseconds))); }

}  // namespace engine

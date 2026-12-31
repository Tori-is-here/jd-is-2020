#include "Thread.h"

namespace engine {

static u32 s_noThreads;

void Mutex::Init() { OSInitMutex(&m_mutex); }

void Mutex::Shutdown() {}

void Mutex::Lock() { OSLockMutex(&m_mutex); }

void Mutex::Unlock() { OSUnlockMutex(&m_mutex); }

void Semaphore::Init(u32 maximum, u32 count) { OSInitSemaphore(&m_semaphore, count); }

void Semaphore::Signal(u32 count)
{
    while (count--)
        OSSignalSemaphore(&m_semaphore);
}

void Semaphore::Wait(u32 count)
{
    while (count--)
        OSWaitSemaphore(&m_semaphore);
}

bbool Semaphore::TryWait() { return OSTryWaitSemaphore(&m_semaphore) > 0; }

void Event::Init(const char* name, bbool autoReset) { InitEvent(&m_data, name, autoReset); }

void Event::Shutdown() {}

void Event::Reset() { ResetEvent(&m_data); }

void Event::Set() { SetEvent(&m_data); }

void Event::Wait() { WaitEvent(&m_data); }

u32 GetCurrentThread()
{
    if (s_noThreads)
        return c_noThread;
    return reinterpret_cast<u32>(OSGetCurrentThread());
}

}  // namespace engine

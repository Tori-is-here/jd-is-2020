#include "Thread.h"
#include "Engine.h"
#include "Memory.h"

namespace engine {

ThreadLocal g_threadId;
ThreadLocal g_threadColor;

void InitEvent(EventData* event, const char* name, bbool autoReset)
{
    OSInitCond(&event->m_condition);
    OSInitMutex(&event->m_mutex);
    event->m_set = 0;
    event->m_autoReset = autoReset;
}

void SetEvent(EventData* event)
{
    OSLockMutex(&event->m_mutex);
    event->m_set = 1;
    OSSignalCond(&event->m_condition);
    OSUnlockMutex(&event->m_mutex);
}

void ResetEvent(EventData* event)
{
    OSLockMutex(&event->m_mutex);
    event->m_set = 0;
    OSUnlockMutex(&event->m_mutex);
}

void WaitEvent(EventData* event)
{
    OSLockMutex(&event->m_mutex);
    while (!event->m_set)
        OSWaitCond(&event->m_condition, &event->m_mutex);
    if (event->m_autoReset)
        event->m_set = 0;
    OSUnlockMutex(&event->m_mutex);
}

void* Thread::Main(void* data)
{
    StartData* start = static_cast<StartData*>(data);
    MemoryManager::Get()->OnThreadStart();
    u32 id = start->m_id;
    if (id != c_noThread) {
        if (g_threadInfo[id].m_hasId)
            SetThread(id);
        g_threadInfo[start->m_id].m_thread = GetCurrentThread();
    } else
        SetThread(c_noThread);

    start->m_function(start->m_argument);

    MemoryManager::Get()->OnThreadEnd();
    Thread* thread = start->m_thread;
    if (thread->m_info->m_unk64)
        thread->m_running = 0;
    Singleton<FileServer>::s_instance->Unk24();
    g_threadId.Set(c_noThread);
    g_threadColor.Set(0);
    return NULL;
}

Thread::Thread() { m_thread = new (MemoryId_Thread) OSThread; }

Thread::~Thread()
{
    if (!OSIsThreadTerminated(m_thread))
        OSCancelThread(m_thread);
    delete m_thread;
    if (m_stack) {
        FreeAligned(m_stack);
        m_stack = NULL;
    }
}

s32 Thread::GetPriority(s32 priority)
{
    switch (priority) {
    case ThreadPriority_Idle:
        return 31;
    case ThreadPriority_Lowest:
        return 30;
    case ThreadPriority_BelowNormal:
        return 17;
    case ThreadPriority_AboveNormal:
        return 15;
    case ThreadPriority_Highest:
        return 1;
    case ThreadPriority_Critical:
        return 0;
    default:
        return 16;
    }
}

void Thread::Start(Function function, void* argument, ThreadInfo* info)
{
    m_info = info;
    m_start.m_function = function;
    m_start.m_argument = argument;
    m_start.m_thread = this;
    m_start.m_id = info->m_id;
    MemoryManager::Get()->PushHeaps(MemoryManager::Heaps_Mem1);
    m_stack = static_cast<u8*>(engine::AllocateAligned(info->m_stackSize, 0x20, MemoryId_Thread, 0));
    MemoryManager::Get()->PopHeaps();
    m_running = 1;
    OSCreateThread(m_thread, Main, &m_start, m_stack + info->m_stackSize, info->m_stackSize,
                   GetPriority(info->m_priority), info->m_detached ? OS_THREAD_ATTR_DETACH : 0);
    FillMemory(m_values, 0, sizeof(m_values));
    m_thread->specific[0] = m_values;
    OSResumeThread(m_thread);
}

void Thread::Resume()
{
    if (!OSIsThreadTerminated(m_thread))
        OSResumeThread(m_thread);
}

void Thread::Join(void* result) { OSJoinThread(m_thread, result); }

void Thread::Terminate()
{
    while (!OSIsThreadTerminated(m_thread))
        OSCancelThread(m_thread);
}

}  // namespace engine

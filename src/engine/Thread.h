#ifndef ENGINE_THREAD_H
#define ENGINE_THREAD_H

#include "EngineTypes.h"

#include <string.h>
#include <revolution/os.h>

namespace engine {

class Mutex {
public:
    void Clear() { FillMemory(&m_mutex, 0, sizeof(m_mutex)); }
    void Init();
    void Shutdown();
    void Lock();
    void Unlock();

private:
    OSMutex m_mutex;
};

class Semaphore {
public:
    void Init(u32 maximum, u32 count);
    void Signal(u32 count);
    void Wait(u32 count);
    bbool TryWait();

private:
    OSSemaphore m_semaphore;
};

struct EventData {
    EventData() : m_set(0), m_autoReset(0) {}

    OSMutex m_mutex;
    OSCond m_condition;
    volatile bbool m_set;
    bbool m_autoReset;  // is over once a thread has waited for it
};

void InitEvent(EventData* event, const char* name, bbool autoReset);
void SetEvent(EventData* event);
void ResetEvent(EventData* event);
void WaitEvent(EventData* event);

class Event {
public:
    void Init(const char* name, bbool autoReset);
    void Reset();
    void Set();
    void Wait();
    void Shutdown();

private:
    EventData m_data;
};

// A lock for short times. The Wii has one core, so it doesn't do anything
class SpinLock {
public:
    SpinLock() : m_value(0) {}

    void Lock();
    void Unlock();

private:
    u32 m_value;
};

// Keeps a mutex locked as long as it exists
class ScopedLock {
public:
    ScopedLock(Mutex& mutex) : m_mutex(&mutex) { m_mutex->Lock(); }
    ScopedLock(Mutex* mutex) : m_mutex(mutex)
    {
        if (m_mutex)
            m_mutex->Lock();
    }
    virtual ~ScopedLock()
    {
        Mutex* none = NULL;
        if (m_mutex != none)
            m_mutex->Unlock();
    }

private:
    Mutex* m_mutex;
};

// The values of each thread
class ThreadLocalStorage {
public:
    static const u32 c_count = 20;

    static ThreadLocalStorage* Get() ALWAYS_INLINE { return s_instance; }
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
            s_object.m_mutex.Shutdown();
            s_instance = NULL;
        }
    }

    s32 AllocateSlot()
    {
        s32 slot = -1;
        m_mutex.Lock();
        for (u32 i = 0; i < c_count; ++i)
        {
            if (!m_used[i])
            {
                slot = i;
                m_used[i] = 1;
                break;
            }
        }
        m_mutex.Unlock();
        return slot;
    }
    void FreeSlot(u32 slot)
    {
        m_mutex.Lock();
        m_used[slot] = 0;
        m_mutex.Unlock();
    }

private:
    void Init()
    {
        FillMemory(m_used, 0, sizeof(m_used));
        FillMemory(m_values, 0, sizeof(m_values));
        OSSetThreadSpecific(0, m_values);
        m_mutex.Init();
    }

    Mutex m_mutex;
    u32 m_used[c_count];
    u32 m_values[c_count];

    static ThreadLocalStorage s_object;
    static ThreadLocalStorage* s_instance;
};

// A value that is different in each thread
class ThreadLocal {
public:
    ThreadLocal()
    {
        m_slot = ThreadLocalStorage::Get()->AllocateSlot();
        Set(0);
    }
    ~ThreadLocal() { ThreadLocalStorage::Get()->FreeSlot(m_slot); }

    void Set(u32 x)
    {
        u32* values = static_cast<u32*>(OSGetThreadSpecific(0));
        values[m_slot] = x;
    }
    u32 Get() const { return static_cast<u32*>(OSGetThreadSpecific(0))[m_slot]; }
    static bbool HasValues() { return OSGetThreadSpecific(0) != NULL; }

private:
    u32 m_slot;
};

extern ThreadLocal g_threadId;
extern ThreadLocal g_threadColor;

static const u32 c_noThread = 0xFFFFFFFF;

// The number of the engine's thread that is running, if it is one of them
inline u32 GetThread()
{
    return g_threadColor.Get() == 0xDF567129 ? g_threadId.Get() : c_noThread;
}

enum ThreadPriority {
    ThreadPriority_Idle,
    ThreadPriority_Lowest,
    ThreadPriority_BelowNormal,
    ThreadPriority_Normal,
    ThreadPriority_AboveNormal,
    ThreadPriority_Highest,
    ThreadPriority_Critical
};

// What the engine knows of each of its threads
struct ThreadInfo {
    static const u32 c_count = 55;
    static const u32 c_nameSize = 64;

    ThreadInfo()
    {
        strncpy(m_name, "", c_nameSize);
        m_name[c_nameSize - 1] = '\0';
        m_processor = 0;
        m_priority = ThreadPriority_Normal;
        m_handleCount = 0;
        m_stringCount = 0;
        m_stackSize = 0x10000;
        m_id = c_noThread;
        m_hasId = 0;
        m_detached = 1;
        m_unk64 = 1;
        m_thread = c_noThread;
        m_unk68 = 0;
    }
    ThreadInfo(const char* name, u32 processor, s32 priority, u32 handleCount, u32 stringCount, u32 stackSize, u32 id,
               bbool hasId, bbool detached, u32 unk64, u32 unk68)
    {
        strncpy(m_name, name, c_nameSize);
        m_name[c_nameSize - 1] = '\0';
        m_processor = processor;
        m_priority = priority;
        m_handleCount = handleCount;
        m_stringCount = stringCount;
        m_stackSize = stackSize;
        m_id = id;
        m_hasId = hasId;
        m_detached = detached;
        m_unk64 = unk64;
        m_unk68 = unk68;
        m_thread = c_noThread;
    }

    char m_name[c_nameSize];
    u32 m_processor;  // the Wii has only one
    s32 m_priority;
    u32 m_handleCount;  // of its part of the handle table, at the start
    u32 m_stringCount;  // how many short strings it can have at a time
    u32 m_stackSize;
    u32 m_id;
    u32 m_thread;  // what GetCurrentThread returns in it
    bbool m_hasId;
    bbool m_detached;
    u32 m_unk64;
    u32 m_unk68;
};

extern ThreadInfo g_threadInfo[ThreadInfo::c_count];

u32 GetCurrentThread();
void ResetThreadMemory();

inline void SetThread(u32 id)
{
    g_threadId.Set(id);
    g_threadColor.Set(0xDF567129);
}

class Thread {
public:
    typedef void (*Function)(void* argument);

    Thread();
    ~Thread();

    void Start(Function function, void* argument, ThreadInfo* info);
    void Resume();
    void Join(void* result);
    void Terminate();

    const ThreadInfo* GetInfo() const { return m_info; }
    bbool IsRunning() const { return m_running; }
    const char* GetName() const { return m_info->m_name; }

private:
    struct StartData {
        Function m_function;
        void* m_argument;
        Thread* m_thread;
        u32 m_id;
    };

    static void* Main(void* data);
    static s32 GetPriority(s32 priority);

    u32 m_values[ThreadLocalStorage::c_count];
    u8* m_stack;
    OSThread* m_thread;
    u32 m_unk58[2];
    StartData m_start;
    bbool m_running;
    ThreadInfo* m_info;
};

}  // namespace engine

#endif  // ENGINE_THREAD_H

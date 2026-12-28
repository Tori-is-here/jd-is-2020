#ifndef ENGINE_THREAD_H
#define ENGINE_THREAD_H

#include "EngineTypes.h"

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
    virtual ~ScopedLock()
    {
        if (m_mutex)
            m_mutex->Unlock();
    }

private:
    Mutex* m_mutex;
};

// A value that is different in each thread
class ThreadLocal {
public:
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

// What the engine knows of each of its threads
struct ThreadInfo {
    static const u32 c_count = 55;

    u8 m_unk0[0x4C];
    u32 m_stringCount;  // how many short strings it can have at a time
    u8 m_unk50[0x1C];
};

extern ThreadInfo g_threadInfo[ThreadInfo::c_count];

}  // namespace engine

#endif  // ENGINE_THREAD_H

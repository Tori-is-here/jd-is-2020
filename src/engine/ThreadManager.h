#ifndef ENGINE_THREAD_MANAGER_H
#define ENGINE_THREAD_MANAGER_H

#include "Singleton.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

class ThreadManager : public Singleton<ThreadManager> {
public:
    virtual ~ThreadManager() {}
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual Thread* Create(u32 (*function)(void* argument), void* argument, ThreadInfo* info) = 0;
    virtual void Destroy(Thread* thread) = 0;
    virtual void Update() = 0;
    virtual const Vector<Thread*>& GetThreads() = 0;
};

class WiiThreadManager : public ThreadManager {
public:
    WiiThreadManager();

    virtual void Unk0C();
    virtual void Unk10();
    virtual void Unk14();
    virtual Thread* Create(u32 (*function)(void* argument), void* argument, ThreadInfo* info);
    virtual void Destroy(Thread* thread);
    virtual void Update();
    virtual const Vector<Thread*>& GetThreads();

private:
    Vector<Thread*> m_threads;
    Mutex m_mutex;
};

}  // namespace engine

#endif  // ENGINE_THREAD_MANAGER_H

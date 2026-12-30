#ifndef ENGINE_THREAD_FACTORY_H
#define ENGINE_THREAD_FACTORY_H

#include "Thread.h"
#include "Vector.h"

namespace engine {

class ThreadFactory {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual Thread* Create(u32 (*function)(void* argument), void* argument, ThreadInfo* info) = 0;
    virtual void Destroy(Thread* thread) = 0;
    virtual void Update() = 0;
    virtual const Vector<Thread*>& GetThreads() = 0;
};

}  // namespace engine

#endif  // ENGINE_THREAD_FACTORY_H

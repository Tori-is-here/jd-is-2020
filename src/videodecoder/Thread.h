#ifndef VIDEODECODER_THREAD_H
#define VIDEODECODER_THREAD_H

#include <stddef.h>

namespace videodecoder {

class Thread;
typedef int (*ThreadFunction)(void* arg);

struct ThreadParams {
    ThreadParams()
        : m_name(NULL), m_processor(0), m_unk8(0), m_priority(3), m_stackSize(0x20000), m_isDetached(false)
    {
    }

    const char* m_name;
    unsigned int m_processor;
    int m_unk8;
    int m_priority;
    unsigned int m_stackSize;
    bool m_isDetached;
};

class ThreadManager {
public:
    virtual ~ThreadManager() {}
    virtual Thread* Create(ThreadFunction function, void* arg, const ThreadParams& params) = 0;
    virtual void Destroy(Thread* thread) = 0;
    virtual void Join(Thread* thread) = 0;
    virtual void Sleep(unsigned int milliseconds) = 0;
    virtual unsigned int GetProcessor(Thread* thread) = 0;
    virtual void SetProcessor(Thread* thread, unsigned int processor) = 0;
    virtual int GetPriority(Thread* thread) = 0;
    virtual void SetPriority(Thread* thread, int priority) = 0;
};

extern ThreadManager* g_threadManager;

Thread* CreateThread(ThreadFunction function, void* arg, const ThreadParams& params);

inline void DestroyThread(Thread* thread) { g_threadManager->Destroy(thread); }
inline void JoinThread(Thread* thread) { g_threadManager->Join(thread); }
inline void SleepThread(unsigned int milliseconds) { g_threadManager->Sleep(milliseconds); }

}  // namespace videodecoder

#endif

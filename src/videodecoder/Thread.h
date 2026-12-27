#ifndef VIDEODECODER_THREAD_H
#define VIDEODECODER_THREAD_H

#include <stddef.h>

namespace videodecoder {

class Thread;
typedef int (*ThreadFunction)(void* arg);

struct ThreadParams {
    ThreadParams()
        : m_name(NULL), m_priority(0), m_unk8(0), m_unkC(3), m_stackSize(0x20000), m_unk14(false)
    {
    }

    const char* m_name;
    unsigned int m_priority;
    int m_unk8;
    int m_unkC;
    unsigned int m_stackSize;
    bool m_unk14;
};

class ThreadManager {
public:
    virtual ~ThreadManager();
    virtual Thread* Create(ThreadFunction function, void* arg, const ThreadParams& params);
    virtual void Destroy(Thread* thread);
    virtual void Join(Thread* thread);
    virtual void Sleep(unsigned int milliseconds);
};

extern ThreadManager* g_threadManager;

Thread* CreateThread(ThreadFunction function, void* arg, const ThreadParams& params);

inline void DestroyThread(Thread* thread) { g_threadManager->Destroy(thread); }
inline void JoinThread(Thread* thread) { g_threadManager->Join(thread); }
inline void SleepThread(unsigned int milliseconds) { g_threadManager->Sleep(milliseconds); }

}  // namespace videodecoder

#endif

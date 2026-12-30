#include "Engine.h"
#include "Memory.h"
#include "ThreadFactory.h"
#include "VideoSystem.h"

// One of the video decoder's threads
class videodecoder::Thread {
public:
    Thread()
        : m_function(NULL), m_argument(NULL), m_thread(NULL)
    {
    }

    virtual ~Thread() {}
    virtual engine::bbool Start(ThreadFunction function, void* arg, const ThreadParams& params);
    virtual void Terminate();
    virtual void Join();

    const engine::ThreadInfo* GetInfo() const { return m_thread->GetInfo(); }

private:
    static u32 Main(void* argument);

    ThreadFunction m_function;
    void* m_argument;
    engine::Thread* m_thread;
    engine::ThreadInfo m_info;
};

namespace engine {

static u32 GetEngineProcessor(u32 processor);
static s32 GetEnginePriority(s32 priority);

}  // namespace engine

namespace videodecoder {

u32 Thread::Main(void* argument)
{
    Thread* thread = static_cast<Thread*>(argument);
    return thread->m_function(thread->m_argument);
}

engine::bbool Thread::Start(ThreadFunction function, void* arg, const ThreadParams& params)
{
    m_function = function;
    m_argument = arg;
    strncpy(m_info.m_name, params.m_name, engine::ThreadInfo::c_nameSize);
    m_info.m_name[engine::ThreadInfo::c_nameSize - 1] = '\0';
    m_info.m_priority = engine::GetEnginePriority(params.m_priority);
    m_info.m_processor = engine::GetEngineProcessor(params.m_processor);
    m_info.m_stackSize = params.m_stackSize;
    m_info.m_unk64 = 0;
    m_info.m_detached = params.m_isDetached;
    m_info.m_unk68 = params.m_unk8;
    m_thread = engine::Singleton<engine::ThreadFactory>::s_instance->Create(Main, this, &m_info);
    return 1;
}

void Thread::Terminate()
{
    m_thread->Terminate();
    engine::Singleton<engine::ThreadFactory>::s_instance->Destroy(m_thread);
    m_thread = NULL;
}

void Thread::Join()
{
    m_thread->Join(NULL);
}

}  // namespace videodecoder

namespace engine {

static u32 GetEngineProcessor(u32 processor)
{
    switch (processor)
    {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    }
    return 0;
}

static s32 GetEnginePriority(s32 priority)
{
    switch (priority)
    {
    case 0:
        return ThreadPriority_Idle;
    case 1:
        return ThreadPriority_Lowest;
    case 2:
        return ThreadPriority_BelowNormal;
    case 3:
        return ThreadPriority_Normal;
    case 4:
        return ThreadPriority_AboveNormal;
    case 5:
        return ThreadPriority_Highest;
    case 6:
        return ThreadPriority_Critical;
    }
    return ThreadPriority_Normal;
}

videodecoder::Thread* VideoThreads::Create(videodecoder::ThreadFunction function, void* arg,
                                           const videodecoder::ThreadParams& params)
{
    videodecoder::Thread* thread = new (MemoryId_Video) videodecoder::Thread;
    thread->Start(function, arg, params);
    return thread;
}

void VideoThreads::Destroy(videodecoder::Thread* thread)
{
    thread->Terminate();
    delete thread;
}

void VideoThreads::Join(videodecoder::Thread* thread)
{
    thread->Join();
}

void VideoThreads::Sleep(unsigned int milliseconds)
{
    engine::Sleep(milliseconds);
}

unsigned int VideoThreads::GetProcessor(videodecoder::Thread* thread)
{
    switch (thread->GetInfo()->m_processor)
    {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 6;
    case 7:
        return 7;
    }
    return 0;
}

void VideoThreads::SetProcessor(videodecoder::Thread*, unsigned int) {}

int VideoThreads::GetPriority(videodecoder::Thread* thread)
{
    switch (thread->GetInfo()->m_priority)
    {
    case ThreadPriority_Idle:
        return 0;
    case ThreadPriority_Lowest:
        return 1;
    case ThreadPriority_BelowNormal:
        return 2;
    case ThreadPriority_Normal:
        return 3;
    case ThreadPriority_AboveNormal:
        return 4;
    case ThreadPriority_Highest:
        return 5;
    case ThreadPriority_Critical:
        return 6;
    }
    return 3;
}

void VideoThreads::SetPriority(videodecoder::Thread*, int) {}

}  // namespace engine

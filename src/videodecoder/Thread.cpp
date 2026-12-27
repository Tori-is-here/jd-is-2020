#include "Thread.h"

namespace videodecoder {

ThreadManager* g_threadManager;

Thread* CreateThread(ThreadFunction function, void* arg, const ThreadParams& params)
{
    return g_threadManager->Create(function, arg, params);
}

}  // namespace videodecoder

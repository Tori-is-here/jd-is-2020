#include "TaskManager.h"

namespace engine {

TaskManager* TaskManager::s_instance;

void TaskManager::Free(Task* task)
{
    if (s_instance)
        s_instance->Delete(task);
    else
        delete task;
}

void TaskManager::Release(Task* task)
{
    if (task && !task->IsKept())
        delete task;
}

void TaskManager::Create() { s_instance = new (MemoryId_Thread) TaskManager; }

void Unk347404()
{
    delete TaskManager::s_instance;
    TaskManager::s_instance = NULL;
}

void TaskManager::Add(Task* task)
{
    task->Run(1);
    Release(task);
}

void TaskManager::Delete(Task* task) { delete task; }

}  // namespace engine

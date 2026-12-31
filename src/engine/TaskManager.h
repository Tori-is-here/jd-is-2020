#ifndef ENGINE_TASK_MANAGER_H
#define ENGINE_TASK_MANAGER_H

#include "EngineTypes.h"
#include "Memory.h"

namespace engine {

// Work that another thread can do
class Task {
public:
    Task() : m_isKept(0), m_unk10(0) { memset(m_unk8, 0, sizeof(m_unk8)); }

    virtual ~Task() {}
    virtual s32 Unk0C() { return 0; }
    virtual void Run(bbool now) {}
    virtual void Unk14() {}

    bbool IsKept() const { return m_isKept; }
    void SetUnk4(bbool x) { m_isKept = x; }

private:
    bbool m_isKept;  // its owner deletes it
    u8 m_unk8[8];
    u32 m_unk10;
};

// The Wii has only one processor, so every task is done at once
class TaskManager {
public:
    ~TaskManager() { s_instance = NULL; }

    static void Create();
    static void Free(Task* task);

    void Add(Task* task);

    static TaskManager* s_instance;

private:
    void Delete(Task* task);
    static void Release(Task* task) NEVER_INLINE;
};

}  // namespace engine

#endif  // ENGINE_TASK_MANAGER_H

#include "HandleTable.h"

namespace engine {

HandleTable::HandleTable()
{
    m_mutex.Init();
    for (u32 i = 0; i < c_threadCount; ++i)
    {
        u32 count = g_threadInfo[i].m_handleCount;
        ThreadPart& part = m_parts[i];
        part.m_mutex.Init();
        part.m_free.Reserve(count);
        part.m_entries.Resize(count);
        for (u32 j = 0; j < count; ++j)
        {
            // The handle 0 stands for no object
            bbool isNull = i == 0 && j == 0;
            if (!isNull)
                part.m_free.push_back(j);
        }
    }
    m_unk4.resize(16);
    m_unk510 = 0;
}

HandleTable::~HandleTable()
{
    for (u32 i = 0; i < c_threadCount; ++i)
        m_parts[i].m_mutex.Shutdown();
    m_mutex.Shutdown();
}

Handle HandleTable::Add(void* object)
{
    u32 thread = GetThread();
    ThreadPart& part = m_parts[thread];
    if (part.m_free.size() == 0)
    {
        part.Reclaim();
        if (part.m_free.size() == 0)
        {
            ScopedLock lock(part.m_mutex);
            u32 count = part.m_entries.GetSize();
            u32 added = count / 2;
            u32 newCount = count + added;
            if (newCount >= Handle::c_maxIndex)
                newCount = Handle::c_maxIndex;
            part.m_entries.Resize(newCount);
            u32 freeCount = part.m_free.size();
            part.m_free.resize(freeCount + added);
            for (u32 i = 0; i < added; ++i)
                part.m_free[freeCount + i] = i + count;
        }
    }
    u32 index = part.m_free.back();
    part.m_free.RemoveLast();
    Entry& entry = part.m_entries[index];
    {
        ScopedLock lock(part.m_mutex);
        entry.m_object = object;
    }
    entry.m_generation = ((entry.m_generation & 0xFF) + 1) & 0xFF;
    return Handle(thread, index, entry.m_generation);
}

void HandleTable::Remove(const Handle& handle)
{
    Handle h = handle;
    ThreadPart& part = m_parts[h.GetThread()];
    ScopedLock lock(part.m_mutex);
    part.Remove(h.GetIndex());
}

void HandleTable::Reset()
{
    u32 thread = GetThread();
    if (thread < Handle::c_maxThreads && g_threadInfo[thread].m_handleCount)
        m_parts[thread].Reclaim();
}

void HandleTable::ThreadPart::Remove(u32 index)
{
    ScopedLock lock(m_mutex);
    m_entries[index].m_object = NULL;
    m_removed.Add(index);
}

void HandleTable::ThreadPart::Reclaim()
{
    ScopedLock lock(m_mutex);
    for (u32 i = 0; i < m_removed.GetSize(); ++i)
        m_free.push_back(m_removed[i]);
    m_removed.Clear();
}

}  // namespace engine

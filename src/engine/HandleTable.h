#ifndef ENGINE_HANDLE_TABLE_H
#define ENGINE_HANDLE_TABLE_H

#include "Singleton.h"
#include "SmallVector.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

// Stands for an object, and is known to be out of date after the object is gone
class Handle {
public:
    static const u32 c_maxThreads = 16;
    static const u32 c_maxIndex = 1 << 20;

    Handle() { Clear(); }
    void Clear() { m_value = 0; }
    Handle(u32 thread, u32 index, u32 generation) : m_value(generation << 24 | index << 4 | thread) {}
    Handle(const Handle& x) : m_value(x.GetValue()) {}

    bbool operator==(const Handle& x) const { return m_value == x.m_value; }
    bbool operator<(const Handle& x) const { return m_value < x.m_value; }
    Handle& operator=(const Handle& x)
    {
        m_value = x.m_value;
        return *this;
    }
    bbool IsValid() const { return m_value != 0; }
    u32 GetValue() const { return m_value; }
    void SetValue(u32 x) { m_value = x; }
    u32 GetThread() const { return m_value & 0xF; }
    u32 GetIndex() const { return m_value >> 4 & 0xFFFFF; }
    u32 GetGeneration() const { return m_value >> 24; }

private:
    u32 m_value;
};

// The objects with a handle. Each thread has its own part, so that they
// seldom wait for each other
class HandleTable : public Singleton<HandleTable> {
public:
    HandleTable();
    virtual ~HandleTable();

    Handle Add(void* object);
    void Remove(const Handle& handle);
    void Reset();

    // The object, or NULL if it is gone
    static void* Get(const Handle& handle)
    {
        if (!handle.IsValid())
            return NULL;
        return s_instance->Get(handle.GetIndex(), handle.GetThread(), handle.GetGeneration());
    }
    static HandleTable* GetInstance() { return s_instance; }
    void* GetObject(const Handle& handle)
    {
        Entry& entry = m_parts[handle.GetThread()].m_entries[handle.GetIndex()];
        if (entry.m_generation != handle.GetGeneration())
            return NULL;
        return entry.m_object;
    }

    void* Get(u32 index, u32 thread, u32 generation)
    {
        Entry& entry = m_parts[thread].m_entries[index];
        if (entry.m_generation != generation)
            return NULL;
        return entry.m_object;
    }

private:
    // Only these threads have handles
    static const u32 c_threadCount = 10;

    struct Entry {
        Entry() : m_generation(0), m_object(NULL) {}

        u32 m_generation;
        void* m_object;
    };

    struct ThreadPart {
        void Remove(u32 index);
        void Reclaim();

        Vector<u32> m_free;
        SmallVector<Entry, 1, 5> m_entries;
        SmallVector<u32, 1, 5> m_removed;  // are free after the current frame
        Mutex m_mutex;
    };

    Vector<s32> m_unk4;
    ThreadPart m_parts[Handle::c_maxThreads];
    u32 m_unk510;
    Mutex m_mutex;
};

inline HandleTable* GetHandles() ALWAYS_INLINE;
inline HandleTable* GetHandles() { return Singleton<HandleTable>::s_instance; }

}  // namespace engine

#endif  // ENGINE_HANDLE_TABLE_H

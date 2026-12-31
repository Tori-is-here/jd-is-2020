#ifndef ENGINE_COMPACT_VECTOR_H
#define ENGINE_COMPACT_VECTOR_H

#include "EngineTypes.h"
#include "Memory.h"

namespace engine {

// A list of plain values that takes only 8 bytes itself. The name is a guess
template <class T>
class CompactVector {
public:
    CompactVector() : m_data(NULL), m_count(0), m_capacity(0) {}
    ~CompactVector() { SetCapacity(0); }

    u16 size() const { return m_count; }
    T& operator[](u16 i) { return m_data[i]; }
    T* begin() { return m_data; }
    T* end() { return m_data + m_count; }

    void push_back(const T& x)
    {
        if (m_count == m_capacity)
            SetCapacity(GetGrowth(m_capacity));
        T* p = new (&m_data[m_count]) T;
        *p = x;
        ++m_count;
    }
    // The new element is not set
    T& push_back()
    {
        if (m_count == m_capacity)
            SetCapacity(GetGrowth(m_capacity));
        T& x = m_data[m_count];
        ++m_count;
        return x;
    }
    void SetSize(u16 count)
    {
        if (count != m_count)
            m_count = count;
    }
    void clear() { SetSize(0); }
    // The last one takes its place
    void RemoveFast(T* p)
    {
        u16 i = p - m_data;
        if (i != m_count - 1)
            m_data[i] = m_data[m_count - 1];
        m_count = u16(m_count - 1);
    }

private:
    static u16 GetGrowth(u16 old)
    {
        u16 capacity = old * 3 / 2 + 4;
        if (capacity > old * 2)
            capacity = old * 2;
        if (capacity < 4)
            capacity = 4;
        return capacity;
    }
    void SetCapacity(u16 capacity)
    {
        if (capacity == m_capacity)
            return;
        if (capacity < m_count)
            m_count = capacity;
        T* data = capacity ? static_cast<T*>(Allocate(capacity * sizeof(T))) : NULL;
        if (m_data)
        {
            if (m_count)
                CopyMemory(data, m_data, m_count * sizeof(T));
            Free(m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }

    T* m_data;
    u16 m_count;
    u16 m_capacity;
};

}  // namespace engine

#endif  // ENGINE_COMPACT_VECTOR_H

#ifndef ENGINE_SMALL_VECTOR_H
#define ENGINE_SMALL_VECTOR_H

#include "EngineTypes.h"

#include <cstring>

namespace engine {

// Where a value is, or -1. The place where the last one was found is tried first
s32 FindValue(u32 x, const u32* data, u32 size, u32& last);

// New elements of an array. Pointers don't get a value
template <class T>
inline void ConstructElements(T* data, u32 first, u32 last)
{
    T* p = data + first;
    T* end = data + last;
    for (; p < end; ++p)
        new (p) T;
}

template <class T>
inline void ConstructElements(T** data, u32 first, u32 last)
{
}

// An array of simple values. Up to N of them are kept inside of the array itself
template <class T, u32 N, u32 Id>
class SmallVector {
public:
    SmallVector() : m_data(NULL), m_size(0), m_capacity(0), m_static(0)
    {
        FillMemory(m_storage, 0, sizeof(m_storage));
        m_lastFound = 0;
        m_memoryId = Id;
    }
    explicit SmallVector(u32 capacity)
    {
        FillMemory(m_storage, 0, sizeof(m_storage));
        m_lastFound = 0;
        m_memoryId = Id;
        m_size = 0;
        m_data = NULL;
        m_capacity = 0;
        m_static = 0;
        Reserve(capacity);
    }
    SmallVector(const SmallVector& x)
    {
        FillMemory(m_storage, 0, sizeof(m_storage));
        m_lastFound = 0;
        m_memoryId = x.m_memoryId;
        m_size = 0;
        m_capacity = 0;
        m_data = NULL;
        SetSize(x.m_size);
        if (m_data)
            CopyMemory(m_data, x.m_data, m_size * sizeof(T));
    }
    ~SmallVector() { FreeData(); }
    void FreeData() ALWAYS_INLINE { SetCapacity(0); }

    SmallVector& operator=(const SmallVector& x)
    {
        if (this != &x)
        {
            SetCapacity(x.m_size);
            Resize(x.m_size);
            CopyMemory(m_data, x.m_data, m_size * sizeof(T));
            m_lastFound = 0;
            m_memoryId = x.m_memoryId;
        }
        return *this;
    }

    u32 GetSize() const { return m_size; }
    u32 GetCapacity() const { return m_capacity; }
    T* GetData() { return m_data; }
    T* begin() { return m_data; }
    T* end() { return m_data + m_size; }
    T& operator[](u32 i) { return m_data[i]; }
    const T& operator[](u32 i) const { return m_data[i]; }
    T RemoveLast()
    {
        u32 last = m_size;
        --last;
        T x = m_data[last];
        m_size = last;
        return x;
    }

    void Clear()
    {
        if (m_size)
            m_size = 0;
    }

    void Insert(u32 i, const T& x)
    {
        u32 count = m_size - i;
        if (m_size == m_capacity)
        {
            u32 capacity = 8;
            if (m_capacity * 2 > 8)
                capacity = m_capacity * 2;
            Reserve(capacity);
        }
        ++m_size;
        if (count)
        {
            T* p = &m_data[i];
            memmove(p + 1, p, count * sizeof(T));
        }
        m_data[i] = x;
    }

    void RemoveFirst()
    {
        --m_size;
        if (m_size)
            memmove(&m_data[0], &m_data[1], m_size * sizeof(T));
    }

    // The last element takes its place
    void RemoveAt(u32 i)
    {
        u32 last = m_size - 1;
        if (i == last)
            m_size = last;
        else
        {
            memmove(&m_data[i], &m_data[last], sizeof(T));
            m_size = m_size - 1;
        }
    }

    // Keeps the order of the others
    void EraseAt(u32 i)
    {
        --m_size;
        if (i != m_size)
            memmove(&m_data[i], &m_data[i + 1], (m_size - i) * sizeof(T));
    }

    // Without values for the new elements
    void SetSize(u32 size)
    {
        if (size > m_capacity)
            Reserve(size);
        m_size = size;
    }

    void Reserve(u32 capacity)
    {
        if (capacity > m_capacity)
            SetCapacity(capacity);
    }

    void Resize(u32 size)
    {
        if (size > m_size)
        {
            if (size > m_capacity)
                Reserve(size);
            ConstructElements(m_data, m_size, size);
            m_size = size;
        }
        else if (size < m_size)
            m_size = size;
    }

    void RemoveAll() { Resize(0); }

    // Makes place for more
    void Grow()
    {
        u32 capacity = 8;
        if (m_capacity * 2 > 8)
            capacity = m_capacity * 2;
        Reserve(capacity);
    }

    void Add(const T& x)
    {
        if (m_size == m_capacity)
            Grow();
        m_data[m_size++] = x;
    }

    // The same, with the capacity to start with
    void Add(const T& x, u32 minCapacity)
    {
        if (m_size == m_capacity)
        {
            u32 capacity = minCapacity;
            if (m_capacity * 2 > minCapacity)
                capacity = m_capacity * 2;
            Reserve(capacity);
        }
        m_data[m_size++] = x;
    }

    // For values of 4 bytes
    s32 Find(const T& x)
    {
        return FindValue(reinterpret_cast<const u32&>(x), reinterpret_cast<const u32*>(m_data), m_size, m_lastFound);
    }

    bbool Contains(const T& x) { return u32(Find(x)) != u32(-1); }

    void SetCapacity(u32 capacity);

private:
    T* m_data;
    u32 m_size;
    u32 m_capacity : 25;
    u32 m_static : 1;  // the elements are in m_storage
    u32 m_memoryId : 6;
    u32 m_storage[(N * sizeof(T) + 3) / 4];
    u32 m_lastFound;
};

template <class T, u32 N, u32 Id>
void SmallVector<T, N, Id>::SetCapacity(u32 capacity)
{
    if (capacity == m_capacity)
        return;
    if (capacity < m_size)
        m_size = capacity;

    T* data;
    bbool isStatic = 0;
    if (capacity <= N)
    {
        isStatic = 1;
        data = capacity ? reinterpret_cast<T*>(m_storage) : NULL;
    }
    else
        data = static_cast<T*>(Allocate(capacity * sizeof(T), m_memoryId));

    if (m_data)
    {
        if (m_size)
            CopyMemory(data, m_data, m_size * sizeof(T));
        if (!m_static)
            Free(m_data);
    }
    m_data = data;
    m_static = isStatic;
    m_capacity = capacity;
}

}  // namespace engine

#endif  // ENGINE_SMALL_VECTOR_H

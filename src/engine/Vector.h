#ifndef ENGINE_VECTOR_H
#define ENGINE_VECTOR_H

#include "EngineTypes.h"

namespace engine {

template <class T>
inline T* Construct(T* p, const T& x)
{
    new (p) T(x);
    return p;
}

template <class T>
inline void Destroy(T* p) { p->~T(); }

template <class T>
class Allocator {
public:
    Allocator() ALWAYS_INLINE {}

    T* Allocate(u32 count, const void*, bbool unk) { return static_cast<T*>(engine::Allocate(count * sizeof(T), unk)); }
    void Deallocate(T*& data) { Free(data); }
};

template <class T>
struct VectorPointer {
    VectorPointer(const Allocator<T>&, T* const& data) : m_data(data) {}

    T* m_data;
};

template <class T>
struct VectorData : VectorPointer<T> {
    VectorData(const Allocator<T>&) : VectorPointer<T>(Allocator<T>(), NULL) {}
};

template <class T>
class VectorBase : public Allocator<T> {
public:
    VectorBase(const Allocator<T>& a) : m_data(a) { Init(); }
    ~VectorBase()
    {
        if (!m_static)
        {
            clear();
            this->Deallocate(m_data.m_data);
            Init();
        }
    }

    u32 size() const { return m_size; }
    T& operator[](u32 i) { return m_data.m_data[i]; }
    const T& operator[](u32 i) const { return m_data.m_data[i]; }
    T* begin() { return m_data.m_data; }
    T* end() { return m_data.m_data + m_size; }

    void clear()
    {
        if (m_data.m_data)
        {
            for (u32 i = 0; i < size(); ++i)
                Destroy(&m_data.m_data[i]);
        }
        m_size = 0;
    }

    void push_back(const T& x)
    {
        if (size() >= m_capacity)
            Grow(size() + 1, size(), 0);
        Construct(m_data.m_data + size(), x);
        ++m_size;
    }

    void resize(u32 count)
    {
        if (count == 0)
            clear();
        else
        {
            if (count == size())
                return;
            if (size() < count)
            {
                reserve(count, 1);
                Fill(m_data.m_data, m_size, count);
            }
            else if (count)
                Shrink(count);
        }
        m_size = count;
    }

protected:
    void Init()
    {
        m_capacity = 0;
        m_size = 0;
        m_data.m_data = NULL;
        m_static = 0;
    }

    // Constructs the elements from first to last
    static void Fill(T* data, u32 first, u32 last)
    {
        for (u32 i = first; i < last; ++i)
            Construct(&data[i], T());
    }

    void Shrink(u32 count) { RemoveAt(count, count); }

    void RemoveAt(u32 count, u32 at)
    {
        u32 removed = size() - count;
        if (size() > count)
        {
            T* p = m_data.m_data + at;
            for (u32 i = 0; i < removed; ++i, ++p)
                Destroy(p);
            u32 after = size() - (at + removed);
            if (after)
            {
                T* to = m_data.m_data + at;
                T* from = m_data.m_data + (at + removed);
                for (u32 i = 0; i < after; ++i, ++from, ++to)
                {
                    Construct(to, *from);
                    Destroy(from);
                }
            }
        }
    }

    void reserve(u32 count, bbool exact) { Grow(count, size(), exact); }
    void Grow(u32 count, u32 at, bbool exact);
    u32 GetGrowth(u32 count)
    {
        u32 capacity = m_capacity + (m_capacity >> 1);
        return count > capacity ? count : capacity;
    }

    u32 m_capacity;
    u32 m_static : 1;  // the elements aren't the vector's own
    u32 m_size : 31;
    VectorData<T> m_data;
};

// Makes room for count elements, with a gap before the elements from at
template <class T>
void VectorBase<T>::Grow(u32 count, u32 at, bbool exact)
{
    u32 capacity = count;
    if (m_capacity >= count)
    {
        if (at == size())
            return;
    }
    {
        T* data = m_data.m_data;
        T* const old = m_data.m_data;
        if (m_capacity < count)
        {
            if (!exact)
                capacity = GetGrowth(count);
            data = this->Allocate(capacity, this, 1);
            m_capacity = capacity;
        }
        if (data)
        {
            if (old)
            {
                if (data != old)
                {
                    T* to = data;
                    for (u32 i = 0; i < at; ++i, ++to)
                    {
                        Construct(to, old[i]);
                        Destroy(&old[i]);
                    }
                }
                if (at != size())
                {
                    T* to = data + count - 1;
                    for (s32 i = size() - 1; i >= (s32)at; --i, --to)
                    {
                        Construct(to, old[i]);
                        Destroy(&old[i]);
                    }
                }
                if (data != old)
                    Free(old);
            }
        }
        m_data.m_data = data;
    }
}

template <class T>
class Vector : public VectorBase<T> {
public:
    Vector() : VectorBase<T>(Allocator<T>()) {}
    ~Vector() { this->clear(); }
};

}  // namespace engine

#endif  // ENGINE_VECTOR_H

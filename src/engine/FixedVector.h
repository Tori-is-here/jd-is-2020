#ifndef ENGINE_FIXED_VECTOR_H
#define ENGINE_FIXED_VECTOR_H

#include "Vector.h"

namespace engine {

// An array inside of the object. Elements that don't fit aren't added
template <class T, u32 N>
class FixedVector {
public:
    FixedVector() : m_size(0) {}
    ~FixedVector() { clear(); }

    u32 size() const { return m_size; }
    T* begin() { return reinterpret_cast<T*>(m_storage); }
    const T* begin() const { return reinterpret_cast<const T*>(m_storage); }
    T& operator[](u32 i) { return begin()[i]; }
    const T& operator[](u32 i) const { return begin()[i]; }

    void clear() { m_size = 0; }
    void push_back(const T& x)
    {
        if (m_size < N)
        {
            begin()[m_size] = x;
            ++m_size;
        }
    }
    void resize(u32 count, const T& x = T())
    {
        if (count == size())
            return;
        if (count > N)
            count = N;
        if (size() < count)
        {
            for (u32 i = size(); i < count; ++i)
                begin()[i] = x;
        }
        else
            RemoveAt(count, count);
        m_size = count;
    }

private:
    // Leaves count elements, by removing some from at
    void RemoveAt(u32 count, u32 at)
    {
        u32 removed = size() - count;
        if (size() > count)
        {
            u32 after = size() - (at + removed);
            if (after)
            {
                for (u32 i = 0; i < after; ++i)
                    begin()[at + i] = begin()[at + removed + i];
            }
        }
    }

    u32 m_storage[N * sizeof(T) / 4];
    u32 m_unk;
    u32 m_size;
};

}  // namespace engine

#endif  // ENGINE_FIXED_VECTOR_H

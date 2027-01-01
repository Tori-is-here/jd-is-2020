#ifndef ENGINE_FIXED_ARRAY_H
#define ENGINE_FIXED_ARRAY_H

#include "EngineTypes.h"

namespace engine {

// A few simple values. Nothing checks that they fit
template <class T, u32 N>
class FixedArray {
public:
    FixedArray() : m_size(0) {}
    FixedArray& operator=(const FixedArray& x)
    {
        m_size = x.m_size;
        for (u32 i = 0; i < m_size; ++i)
            m_items[i] = x.m_items[i];
        return *this;
    }

    u32 GetSize() const { return m_size; }
    T& operator[](u32 i) { return m_items[i]; }
    const T& operator[](u32 i) const { return m_items[i]; }
    void SetSize(u32 x) { m_size = x; }
    void Add(const T& x) { m_items[m_size++] = x; }

private:
    T m_items[N];
    u32 m_size;
};

}  // namespace engine

#endif  // ENGINE_FIXED_ARRAY_H

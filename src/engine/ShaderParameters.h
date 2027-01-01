#ifndef ENGINE_SHADER_PARAMETERS_H
#define ENGINE_SHADER_PARAMETERS_H

#include "Matrix44.h"

namespace engine {

class Serializer;

// Four numbers that start as 0
struct ShaderVector {
    ShaderVector() : m_x(0.0f), m_y(0.0f), m_z(0.0f), m_w(0.0f) {}

    ShaderVector& operator=(const ShaderVector& x)
    {
        m_x = x.m_x;
        m_y = x.m_y;
        m_z = x.m_z;
        m_w = x.m_w;
        return *this;
    }

    bbool operator==(const ShaderVector& x) const { return m_x == x.m_x && m_y == x.m_y && m_z == x.m_z && m_w == x.m_w; }

    f32 m_x;
    f32 m_y;
    f32 m_z;
    f32 m_w;
};

template <class T>
void FillRange(T*& i, T* const& end, const T& x)
{
    for (; i != end; ++i)
        *i = x;
}

template <class T>
void Fill(T* begin, T* end, const T& x)
{
    T* i = begin;
    FillRange(i, end, x);
}

template <class T>
inline bool IsEqual(const T* i, const T* end, const T* other)
{
    for (; i != end; ++i, ++other)
    {
        if (!(*i == *other))
            return false;
    }
    return true;
}

// The values that a material gives to its shader
template <u32 Floats, u32 Integers, u32 Vectors>
struct ShaderParameters {
    static const char* GetTypeName();

    ShaderParameters()
    {
        Fill(m_floats, m_floats + Floats, 0.0f);
        Fill(m_integers, m_integers + Integers, s32(0));
        Fill(m_vectors, m_vectors + Vectors, ShaderVector());
    }

    bool operator==(const ShaderParameters& x) const
    {
        return IsEqual(m_floats, m_floats + Floats, x.m_floats) && IsEqual(m_integers, m_integers + Integers, x.m_integers) && IsEqual(m_vectors, m_vectors + Vectors, x.m_vectors);
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 m_floats[Floats];
    s32 m_integers[Integers];
    ShaderVector m_vectors[Vectors];
};

}  // namespace engine

#endif  // ENGINE_SHADER_PARAMETERS_H

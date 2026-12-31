#ifndef ENGINE_ARCHIVE_VECTOR_H
#define ENGINE_ARCHIVE_VECTOR_H

#include "Archive.h"
#include "Matrix44.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

// Read or write something that a vector contains

inline void Serialize(u32& x, Archive& archive) { archive.Serialize(x); }
inline void Serialize(s32& x, Archive& archive) { archive.Serialize(reinterpret_cast<u32&>(x)); }
inline void Serialize(f32& x, Archive& archive) { archive.Serialize(reinterpret_cast<u32&>(x)); }

template <class T>
inline void Serialize(T& x, Archive& archive)
{
    x.Serialize(archive);
}

template <class T>
inline void Serialize(Vector<T>& x, Archive& archive)
{
    if (archive.IsReading())
    {
        u32 count = 0;
        archive.Serialize(count);
        x.clear();
        x.resize(count);
    }
    else
    {
        u32 count = x.size();
        archive.Serialize(count);
    }
    for (typename Vector<T>::Iterator i = x.begin(); i != x.end(); ++i)
        Serialize(*i, archive);
}

}  // namespace engine

#endif  // ENGINE_ARCHIVE_VECTOR_H

#ifndef ENGINE_SERIALIZED_VEC4_H
#define ENGINE_SERIALIZED_VEC4_H

#include "Matrix44.h"

namespace engine {

class Serializer;

// Four numbers of a file
struct SerializedVec4 : public Vec4 {
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_SERIALIZED_VEC4_H

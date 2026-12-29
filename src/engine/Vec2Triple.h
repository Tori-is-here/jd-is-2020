#ifndef ENGINE_VEC2_TRIPLE_H
#define ENGINE_VEC2_TRIPLE_H

#include "Vec.h"

namespace engine {

class Serializer;

// The real names of these are not known
struct Vec2Pair {
    static const char* GetTypeName() { return NULL; }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec2 m_unk0;
    Vec2 m_unk8;
};

struct Vec2Triple {
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec2Pair m_unk0;
    Vec2 m_unk10;
};

}  // namespace engine

#endif  // ENGINE_VEC2_TRIPLE_H

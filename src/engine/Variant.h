#ifndef ENGINE_VARIANT_H
#define ENGINE_VARIANT_H

#include "String8.h"

namespace engine {

class Serializer;

// A value of one of several types. The names are guesses
class Variant {
public:
    enum Type { Type_None, Type_S32, Type_U32, Type_U64, Type_F32, Type_String };

    static const char* GetTypeName() NEVER_INLINE { return NULL; }

    Variant();
    Variant(const Variant& x);
    virtual ~Variant() {}

    Variant& operator=(const Variant& x);

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Clear();

private:
    Type m_type;
    union {
        s32 m_s32;
        u32 m_u32;  // for a string it is the id
        u64 m_u64;
        f32 m_f32;
    };
    String8 m_string;
};

}  // namespace engine

#endif  // ENGINE_VARIANT_H

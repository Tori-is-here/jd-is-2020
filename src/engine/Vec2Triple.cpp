#include "Vec2Triple.h"

#include "Serializer.h"

namespace engine {

inline void Vec2Pair::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_unk0);
    serializer.SerializeVec2(NULL, m_unk8);
}

inline void Vec2Pair::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Vec2Triple::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Vec2Triple::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_unk0, flags);
    serializer.SerializeVec2(NULL, m_unk10);
}

}  // namespace engine

#include "Vec2Triple.h"

#include "Serializer.h"

namespace engine {

inline void Vec2Pair::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_xAxis);
    serializer.SerializeVec2(NULL, m_yAxis);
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

const char* Vec2Triple::GetTypeName() { return NULL; }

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
    SerializeMember(serializer, m_axes, flags);
    serializer.SerializeVec2(NULL, m_position);
}

}  // namespace engine

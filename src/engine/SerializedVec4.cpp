#include "SerializedVec4.h"
#include "Serializer.h"

namespace engine {

void SerializedVec4::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SerializedVec4::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_x);
    serializer.SerializeF32(NULL, m_y);
    serializer.SerializeF32(NULL, m_z);
    serializer.SerializeF32(NULL, m_w);
}

}  // namespace engine

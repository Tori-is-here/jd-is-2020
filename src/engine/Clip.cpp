#include "Clip.h"

#include "Serializer.h"

namespace engine {

void Clip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Clip::SerializeMembers(Serializer& serializer, u32 flags)
{
    // Not used in this version
    u32 id = 0;
    s32 isActive = 1;
    serializer.SerializeU32(NULL, id);
    serializer.SerializeU32(NULL, id);
    serializer.SerializeS32(NULL, isActive);
    serializer.SerializeS32(NULL, m_start);
    serializer.SerializeS32(NULL, m_length);
}

Clip::Clip() : m_start(0), m_length(0) {}

Clip::~Clip() {}

Beat Clip::GetLengthInBeats() const { return Beat(GetLength() / c_ticksPerBeat); }

Beat Clip::GetStartBeat() const { return Beat(GetStart() / c_ticksPerBeat); }

}  // namespace engine

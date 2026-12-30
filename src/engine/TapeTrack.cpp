#include "Engine.h"
#include "Serializer.h"
#include "Tape.h"

namespace engine {

void TapeTrack::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeTrack::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_id);
    serializer.SerializeString(NULL, m_name);
}

bbool TapeTrack::IsClass(u32 id) const { return id == c_id; }

void* TapeTrack::Create() const { return new (MemoryId_Serializer) TapeTrack; }

}  // namespace engine

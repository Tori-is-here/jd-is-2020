#include "Engine.h"
#include "Serializer.h"
#include "Tape.h"

namespace engine {

void TapeUnk6671DFCF::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeUnk6671DFCF::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_unk4);
}

bbool TapeUnk6671DFCF::IsClass(u32 id) const { return id == c_id; }

void* TapeUnk6671DFCF::Create() const { return new (MemoryId_Serializer) TapeUnk6671DFCF; }

}  // namespace engine

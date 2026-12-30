#include "MaterialGraphicUVRotationClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicUVRotationClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicUVRotationClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_angle, flags);
    SerializeMember(serializer, m_centerX, flags);
    SerializeMember(serializer, m_centerY, flags);
}

ClipPlayer* MaterialGraphicUVRotationClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicUVRotationClipPlayer(this); }

}  // namespace engine

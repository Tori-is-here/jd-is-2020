#include "MaterialGraphicUVScaleClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicUVScaleClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicUVScaleClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_scaleX, flags);
    SerializeMember(serializer, m_scaleY, flags);
    SerializeMember(serializer, m_centerX, flags);
    SerializeMember(serializer, m_centerY, flags);
}

ClipPlayer* MaterialGraphicUVScaleClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicUVScaleClipPlayer(this); }

}  // namespace engine

#include "MaterialGraphicClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_layer);
    serializer.SerializeU32(NULL, m_transform);
}

MaterialGraphicClip::MaterialGraphicClip() { m_layer = m_transform = 0; }

}  // namespace engine

#include "MaterialGraphicEnableLayerClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicEnableLayerClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicEnableLayerClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isLayerUsed);
}

ClipPlayer* MaterialGraphicEnableLayerClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicEnableLayerClipPlayer(this); }

MaterialGraphicEnableLayerClip::MaterialGraphicEnableLayerClip() : m_isLayerUsed(1) {}

}  // namespace engine

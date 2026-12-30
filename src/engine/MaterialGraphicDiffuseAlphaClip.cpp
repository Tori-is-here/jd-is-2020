#include "MaterialGraphicDiffuseAlphaClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicDiffuseAlphaClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicDiffuseAlphaClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_alpha, flags);
}

ClipPlayer* MaterialGraphicDiffuseAlphaClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicDiffuseAlphaClipPlayer(this); }

}  // namespace engine

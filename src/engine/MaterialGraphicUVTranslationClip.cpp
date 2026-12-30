#include "MaterialGraphicUVTranslationClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicUVTranslationClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicUVTranslationClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
}

ClipPlayer* MaterialGraphicUVTranslationClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicUVTranslationClipPlayer(this); }

}  // namespace engine

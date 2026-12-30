#include "PivotClip.h"

#include "MaterialGraphicComponent.h"
#include "Serializer.h"

namespace engine {

void PivotClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PivotClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
    serializer.BeginEnum(NULL, m_anchor);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_TopLeft, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Center, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Left, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Right, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Top, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_TopRight, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Bottom, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_BottomLeft, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_BottomRight, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(MaterialGraphicComponent::Anchor_Custom, NULL);
    serializer.EndEnum();
}

ClipPlayer* PivotClip::CreatePlayer() { return new (MemoryId_Sequence) PivotClipPlayer(this); }

PivotClip::PivotClip() : m_anchor(MaterialGraphicComponent::Anchor_Center) {}

}  // namespace engine

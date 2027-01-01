#include "FxDescriptor.h"
#include "Serializer.h"

namespace engine {

void FxDescriptor::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FxDescriptor::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    SerializeMember(serializer, m_generator, flags);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angle));
    serializer.SerializeF32(NULL, m_minDelay);
    serializer.SerializeF32(NULL, m_maxDelay);
    SerializeMember(serializer, m_frequencyInput, flags);
    SerializeMember(serializer, m_countInput, flags);
    SerializeMember(serializer, m_unkB1C, flags);
    SerializeMember(serializer, m_speedInput, flags);
    SerializeMember(serializer, m_unkB54, flags);
    SerializeMember(serializer, m_unkB70, flags);
    SerializeMember(serializer, m_unkB8C, flags);
    SerializeMember(serializer, m_alphaInput, flags);
}

FxDescriptor::FxDescriptor() : m_angle(Angle::c_zero), m_minDelay(0.0f), m_maxDelay(0.0f) {}

}  // namespace engine

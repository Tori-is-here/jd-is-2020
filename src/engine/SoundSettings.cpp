#include "SoundConfig.h"
#include "Serializer.h"
#include "SoundModifier.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void SoundBus_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundBus_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeString(NULL, m_name);
    SerializeIds(serializer, m_children);
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_volume));
    serializer.SerializeF32(NULL, m_filterFrequency);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_filterType));
    DescribeValue(serializer, FilterType_LowPass);
    DescribeValue(serializer, FilterType_BandPass);
    DescribeValue(serializer, FilterType_None);
    DescribeValue(serializer, FilterType_HighPass);
    serializer.EndEnum();
    ObjectFactory* factory = &GetSound()->m_modifierFactory;
    SerializeObjects(serializer, m_modifiers, factory, flags);
    serializer.SerializeU32(NULL, m_unk38);
    if ((flags & 0x41) && !(serializer.m_flags & Serializer::Flag_Unk4))
        UpdateId();
}

u32 SoundModifier_Template::GetClassId() const { return 0x73500C15; }

const char* SoundModifier_Template::GetTypeName() { return GetName(); }

void BusMix::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void BusMix::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_priority);
    serializer.SerializeF32(NULL, m_duration);
    serializer.SerializeF32(NULL, m_fadeInTime);
    serializer.SerializeF32(NULL, m_fadeOutTime);
    SerializeVector(serializer, m_buses, flags);
}

void SoundConfig_Template::MusicSet::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

__declspec(weak) void SoundConfig_Template::MusicSet::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeId(NULL, m_bus);
}

void SoundConfig_Template::Player::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundConfig_Template::Player::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeU32(NULL, m_channelCount);
}

SoundBus_Template::SoundBus_Template()
    : m_id(StringId::c_invalid), m_filterType(FilterType_None), m_filterFrequency(1.0f), m_filterQuality(1.0f), m_unk38(-1)
{
}

void SoundBus_Template::UpdateId() { m_id = StringId(m_name); }

BusMix::BusMix() : m_id(StringId::c_invalid), m_priority(1), m_duration(-1.0f), m_fadeInTime(1.0f), m_fadeOutTime(1.0f) {}

}  // namespace engine

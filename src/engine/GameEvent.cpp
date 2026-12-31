#pragma inline_depth(7)

#include "GameEvent.h"
#include "Serializer.h"
#include "SoundCommand.h"

namespace engine {

void GameEvent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void GameEvent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_unk4);
}

void EventTrigger::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventTrigger::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_start);
    serializer.SerializeU32(NULL, reinterpret_cast<u32&>(m_unk18));
}

__declspec(weak) void EventTeleport::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventTeleport::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_hasTransform);
}

__declspec(weak) void EventUnk4ED0D69F::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventUnk4ED0D69F::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

__declspec(weak) void EventVideoCapture::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventVideoCapture::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_unk10);
    serializer.SerializePath(NULL, m_path);
}

__declspec(weak) void EventAnimChanged::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventAnimChanged::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

__declspec(weak) void EventSetFloatInput::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventSetFloatInput::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeF32(NULL, m_value);
}

__declspec(weak) void EventPlayMusic::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventPlayMusic::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_unk10);
    serializer.SerializeU32(NULL, m_music);
    serializer.SerializeId(NULL, m_part);
    serializer.SerializeF32(NULL, m_fadeInTime);
    serializer.SerializeF32(NULL, m_fadeOutTime);
    serializer.Unk9C(NULL, reinterpret_cast<u32&>(m_volume));
    serializer.SerializeU32(NULL, m_unk28);
    serializer.SerializeS32(NULL, m_unk2C);
    serializer.SerializeF32(NULL, m_unk30);
    serializer.SerializeId(NULL, m_bus);
    serializer.SerializeF32(NULL, m_delay);
}

void EventPlayMusic::Reset()
{
    m_unk10 = StringId::c_invalid;
    m_music = StringId::c_invalid.Get();
    m_part = StringId::c_invalid;
    m_fadeInTime = 0.0f;
    m_fadeOutTime = 0.0f;
    m_unk28 = -1;
    m_unk2C = 1;
    m_unk30 = 0.0f;
    m_bus = StringId(u32(0x337E2A2C));
    m_delay = 0.0f;
}

__declspec(weak) void EventBusMix::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventBusMix::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeString(NULL, m_text);
    serializer.SerializeS32(NULL, m_isStart);
    SerializeMember(serializer, m_mix, flags);
    if ((flags & 0x41) && !(serializer.m_flags & Serializer::Flag_Unk4))
        m_name = StringId(m_text);
}

void EventBusFade::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventBusFade::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_fade.m_name);
    serializer.SerializeId(NULL, m_fade.m_bus);
    serializer.SerializeF32(NULL, m_fade.m_duration);
    serializer.Unk60(NULL, reinterpret_cast<u8&>(m_fade.m_isFadeIn));
}

void EventMovieEnd::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventMovieEnd::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

__declspec(weak) void EventGroupAction::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void EventGroupAction::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GameEvent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

u32 SoundCommand::GetClassId() const { return 0x6BB2DD61; }

}  // namespace engine

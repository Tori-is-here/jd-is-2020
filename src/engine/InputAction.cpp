#include "InputActionMaps.h"
#include "Serializer.h"

namespace engine {

void InputAction::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_id);
    SerializeVector(serializer, m_controls, flags);
}

__declspec(weak) void InputAction9ED03AF7::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputAction9ED03AF7::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    InputAction::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_unk14);
}

__declspec(weak) void InputActionC806D517::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputActionC806D517::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    InputAction9ED03AF7::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

__declspec(weak) void InputAction7C26B061::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

__declspec(weak) void InputAction7C26B061::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    InputAction9ED03AF7::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void InputActionC43E9F13::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputActionC43E9F13::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    InputAction::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_1, NULL);
    serializer.EndEnum();
}

void InputActionB36DD730::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 8);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputActionB36DD730::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    InputAction::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_unk20);
}

}  // namespace engine

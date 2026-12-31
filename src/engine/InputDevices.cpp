#include "InputDevices.h"
#include "Serializer.h"

namespace engine {

__declspec(weak) void InputDevices_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputDevices_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_devices, flags);
}

InputDevices_Template::~InputDevices_Template() {}

}  // namespace engine

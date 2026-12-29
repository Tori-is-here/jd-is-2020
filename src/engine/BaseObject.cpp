#include "BaseObject.h"

#include "Serializer.h"

namespace engine {

void BaseObject::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

u32 BaseObject::GetClassId() const { return c_id; }

bbool BaseObject::IsClass(u32 id) const { return id == c_id; }

void* BaseObject::Create() const { return New(); }

BaseObject::~BaseObject()
{
    if (m_handle.IsValid())
    {
        Handle handle(m_handle);
        GetHandles()->Remove(handle);
    }
}

}  // namespace engine

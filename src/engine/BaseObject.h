#ifndef ENGINE_BASE_OBJECT_H
#define ENGINE_BASE_OBJECT_H

#include "HandleTable.h"
#include "ObjectFactory.h"

namespace engine {

// An object that others can refer to with a handle
class BaseObject : public FactoryObject {
public:
    static const u32 c_id = 0xBFC64EFB;

    enum Type {
        Type_Frise = 2,
        Type_MetaFrieze = 3,
        Type_Actor = 4,
        Type_Scene = 6,
        Type_Unknown = 9
    };

    static BaseObject* New() { return new (MemoryId_Serializer) BaseObject; }

    BaseObject() { m_handle = GetHandles()->Add(this); }
    virtual ~BaseObject()
    {
        if (m_handle.IsValid())
            GetHandles()->Remove(Handle(m_handle));
    }

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags) {}
    virtual Type GetType() const { return Type_Unknown; }

    const Handle& GetHandle() const { return m_handle; }

protected:
    Handle m_handle;
};

}  // namespace engine

#endif  // ENGINE_BASE_OBJECT_H

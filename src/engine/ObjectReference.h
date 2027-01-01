#ifndef ENGINE_OBJECT_REFERENCE_H
#define ENGINE_OBJECT_REFERENCE_H

#include "HandleTable.h"

namespace engine {

// Refers to an object that may be gone already
class ObjectReference : public Handle {
public:
    // Refers to nothing
    static const ObjectReference c_none;

    ObjectReference() {}
    ObjectReference(const Handle& handle) : Handle(handle) {}

    const Handle& GetHandle() const { return *this; }
    void* Get() const
    {
        if (!IsValid())
            return NULL;
        return HandleTable::GetInstance()->GetObject(*this);
    }
    // The object as a T, which it has to be
    template <class T>
    T* GetAs() const
    {
        if (void* object = Get())
            return static_cast<T*>(object);
        return NULL;
    }
    // For one that refers to something
    void* GetValid() const { return GetHandles()->Get(GetIndex(), GetThread(), GetGeneration()); }
};

// The same as GetAs, but compiled in another way
template <class T>
inline T* GetObjectAs(const ObjectReference& x)
{
    if (T* object = static_cast<T*>(HandleTable::Get(x)))
        return object;
    return NULL;
}

}  // namespace engine

#endif  // ENGINE_OBJECT_REFERENCE_H
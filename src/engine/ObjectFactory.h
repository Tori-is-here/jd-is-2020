#ifndef ENGINE_OBJECT_FACTORY_H
#define ENGINE_OBJECT_FACTORY_H

#include "Map.h"
#include "Vector.h"

namespace engine {

class Serializer;

// An object that can be made from the id of its class
class FactoryObject {
public:
    virtual ~FactoryObject() {}

    virtual bbool IsClass(u32 id) const { return 0; }
    virtual u32 GetClassId() const = 0;
    virtual void Serialize(Serializer& serializer, u32 flags) {}
    virtual void* Create() const { return NULL; }
};

// The object as a class that is derived from its own, if it is one
template <class T, class U>
inline T* DynamicCast(U* x)
{
    if (x)
    {
        if (x->IsClass(T::c_id))
            return static_cast<T*>(x);
    }
    return NULL;
}

// Knows how to make objects from the ids of their classes
class ObjectFactory {
public:
    struct Entry {
        void* (*m_create)();
        void* (*m_createAt)(void* memory);
        u32 m_unk8;
        u32 m_unkC;
        u32 m_alignment;
        u32 m_size;
        u32 m_unk18;
    };

    Entry* Find(u32 id)
    {
        Map<u32, u32>::Node* node = m_indices.Find(id);
        if (node != m_indices.GetEnd())
            return &m_entries[node->m_value.m_second];
        return NULL;
    }

private:
    u8 m_unk0[0xC];
    Vector<Entry> m_entries;
    Map<u32, u32> m_indices;
};

}  // namespace engine

#endif  // ENGINE_OBJECT_FACTORY_H

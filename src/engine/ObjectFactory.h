#ifndef ENGINE_OBJECT_FACTORY_H
#define ENGINE_OBJECT_FACTORY_H

#include "Map.h"
#include "StringId.h"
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

// The object as a class that is derived from its own, if it is one. The id is
// that of the class
template <class T, class U>
inline T* DynamicCast(U* x, u32 id)
{
    if (x)
    {
        if (x->IsClass(id))
            return static_cast<T*>(x);
    }
    return NULL;
}

// Knows how to make objects from the ids of their classes. All factories are in
// a list, except the global one
class ObjectFactory {
public:
    struct Entry {
        void* (*m_create)();
        void* (*m_createAt)(void* memory);
        bbool (*m_isClass)(u32 id);
        u32 m_id;
        u32 m_alignment;
        u32 m_size;
        u32 m_unk18;
    };

    ObjectFactory(const String8& name);
    ~ObjectFactory() { Unregister(); }

    void Register();
    void Unregister();
    void Add(u32 id, void* (*create)(), void* (*createAt)(void* memory), bbool (*isClass)(u32 id), u32 alignment, u32 size, u32 unk18);

    Entry* Find(u32 id)
    {
        const StringId key(id);
        Map<u32, s32>::Iterator i = m_indices.Find(key.Get());
        if (i != m_indices.GetEnd())
            return &m_entries[i->m_second];
        return NULL;
    }

    void* Create(u32 id)
    {
        const u32& key = id;
        Map<u32, s32>::Iterator i = m_indices.Find(key);
        if (i != m_indices.GetEnd())
            return m_entries[i->m_second].m_create();
        return NULL;
    }

private:
    String8 m_name;
    Vector<Entry> m_entries;
    Map<u32, s32> m_indices;
};

template <class T>
inline T* AllocateObject()
{
    return new (MemoryId_Serializer) T;
}

// Makes an object of a class that a factory knows
template <class T>
T* NewObject()
{
    return AllocateObject<T>();
}

// The same for a factory
template <class T>
inline void* CreateObject()
{
    return new (MemoryId_Serializer) T;
}

}  // namespace engine

#endif  // ENGINE_OBJECT_FACTORY_H

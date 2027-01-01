#ifndef ENGINE_SERIALIZER_H
#define ENGINE_SERIALIZER_H

#include "ObjectFactory.h"
#include "ObjectPath.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Archive;
template <class K, class V>
class Map;
class Color;
class ColorInteger;
class ObjectPath;
class Path;
class PathPointer;
class Unk11117C;
struct Matrix44;
struct Vec2;
struct Vec3;

// A place in memory
class MemoryPosition {
public:
    MemoryPosition() : m_position(0) {}

    void Clear() { m_position = 0; }
    void Align(u32 alignment);
    void Add(u32 size) { m_position += size; }
    void Add(u32 size, u32 alignment)
    {
        Align(alignment);
        m_position += size;
    }
    u32 Get() const { return m_position; }

protected:
    u32 m_position;
};

// The memory that objects are read into, if it is known how much they need
class ObjectMemory : public MemoryPosition {
public:
    ObjectMemory() : m_data(NULL) {}

    void Set(void* data)
    {
        m_position = 0;
        m_data = static_cast<u8*>(data);
    }
    void Clear()
    {
        MemoryPosition::Clear();
        m_data = NULL;
    }
    void SetText(String8& text, u32 length);
    // Its elements are in the memory
    template <class T>
    void SetVector(Vector<T>& x, u32 count);
    template <class K, class V>
    void SetMap(Map<K, V>& x, u32 count);
    template <class T>
    T* New();
    // Makes the object in the memory
    void* CreateObject(const ObjectFactory::Entry& entry)
    {
        void* object;
        if (m_data)
        {
            Align(entry.m_alignment);
            object = entry.m_createAt(m_data + m_position);
            m_position += entry.m_size;
        }
        else
            object = entry.m_create();
        return object;
    }

private:
    u8* m_data;
};

template <class T>
T* ObjectMemory::New()
{
    T* x;
    if (m_data)
    {
        Align(4);
        void* p = m_data + m_position;
        m_position += sizeof(T);
        x = new (p) T;
    }
    else
        x = new (MemoryId_Serializer) T;
    return x;
}

template <class T>
void ObjectMemory::SetVector(Vector<T>& x, u32 count)
{
    if (m_data)
    {
        if (count)
        {
            Align(__alignof__(T));
            x.SetStatic(m_data + m_position, count);
            m_position += count * sizeof(T);
        }
        else
            x.SetStatic(NULL, 0);
    }
    else
        x.resize(count);
}

// Reads or writes the members of objects. They give their names, so that a
// format can use them. The functions that begin something return whether it is
// there
class SerializerInterface {
public:
    virtual ~SerializerInterface() {}

    virtual void Unk0C(const char* name) {}
    virtual void Unk10(const char* name) {}
    virtual void Unk14(const char* name, u32 unk) {}
    virtual void Unk18(const char* name, u32 unk) {}
    virtual void Unk1C(const char* type) {}
    // Whether it wants to know what members there are, not their values
    virtual bbool IsDescribing() { return 0; }
    virtual bbool BeginType(const char* name, u32 unk) { return 0; }
    virtual bbool BeginObject(const char* name) { return BeginItem(name, 0); }
    virtual bbool BeginItem(const char* name, u32 index) = 0;
    virtual void EndObject() = 0;
    virtual void SerializeBool(const char* name, bbool& x) = 0;
    virtual void SerializeS8(const char* name, s8& x) = 0;
    virtual void SerializeU8(const char* name, u8& x) = 0;
    virtual void SerializeS16(const char* name, s16& x) = 0;
    virtual void SerializeS32(const char* name, s32& x) = 0;
    virtual void SerializeU16(const char* name, u16& x) = 0;
    virtual void SerializeU32(const char* name, u32& x) = 0;
    virtual void Unk50(const char* name, u32& x, u32 unk) = 0;
    virtual void SerializeU64(const char* name, u64& x) = 0;
    virtual void SerializeF32(const char* name, f32& x) = 0;
    virtual void SerializeF64(const char* name, f64& x) = 0;
    virtual void Unk60(const char* name, u8& x) = 0;
    virtual void SerializeVec2(const char* name, Vec2& x) = 0;
    virtual void SerializeVec3(const char* name, Vec3& x) = 0;
    virtual void SerializeMatrix44(const char* name, Matrix44& x) = 0;
    virtual void SerializeObjectPath(const char* name, ObjectPath& x) = 0;
    virtual void SerializeColor(const char* name, Color& x) = 0;
    virtual void SerializeColorInteger(const char* name, ColorInteger& x) = 0;
    virtual void SerializeString(const char* name, String8& x) = 0;
    virtual void Unk80(const char* name, u32& x) = 0;
    virtual void Unk84(const char* name, u32& x) = 0;
    virtual void SerializePath(const char* name, Path& x) = 0;
    virtual void Unk8C(const char* name, Path& x) = 0;
    virtual void SerializePathPointer(const char* name, PathPointer& x) = 0;
    virtual void Unk94() = 0;
    virtual void SerializeId(const char* name, StringId& x) = 0;
    virtual void Unk9C(const char* name, u32& x) = 0;
    virtual void UnkA0(const char* name, u32& x) = 0;
    virtual void UnkA4(const char* name, u32& x) = 0;
    virtual void SerializeArchive(const char* name, Archive& x) {}
    // Between these come the values that it can have
    virtual void BeginEnum(const char* name, u32& x) = 0;
    virtual void UnkB0(const char* name, u32& x, u32 unk) { BeginEnum(name, x); }
    // For the next value
    virtual void DescribeEnumAttributes(const char* attributes) {}
    virtual void DescribeEnumValue(u32 value, const char* name) = 0;
    virtual void EndEnum() = 0;
    virtual void UnkC0(const char* name, u32& x) { BeginEnum(name, x); }
    virtual void UnkC4() { EndEnum(); }
    virtual void UnkC8() {}
    virtual void UnkCC() {}
    virtual void SerializeName(StringId& x) { SerializeId("NAME", x); }
    virtual void SerializeName(String8& x) { SerializeString("NAME", x); }
    // Whether members are used that depend on the flags
    virtual bbool BeginCondition(u32 flags, u32 condition) = 0;
    virtual void EndCondition() {}
    virtual void UnkE0(bbool x) {}
    virtual void UnkE4() {}
    virtual void DescribeFactory(const char* name, ObjectFactory* factory, u32 unk) {}
    // For 1 it has values of the first type, for 2 the first type is of their names
    virtual void DescribeArray(const char* name, u32 dimensions, const char* type1, const char* type2, u32 unk) {}
    virtual void DescribeObject(const char* name, const char* type, u32 unk1, u32 unk2) {}
    virtual bbool ReadCount(const char* name, u32& count) = 0;
    virtual bbool WriteCount(const char* name, u32 count) = 0;
};

// What the formats have in common
class Serializer : public SerializerInterface {
public:
    enum Flag {
        Flag_Unk1 = 0x1,
        Flag_Unk2 = 0x2,
        Flag_Unk4 = 0x4,
        Flag_WriteSizes = 0x8,
        Flag_Unk10 = 0x10,
        Flag_Unk20 = 0x20
    };

    enum Condition {
        Condition_Unk100 = 0x100,
        Condition_Unk200 = 0x200,
        Condition_Unk400 = 0x400,
        Condition_UnkC0 = 0xC0,
        Condition_Data = 0xC3
    };

    Serializer() : m_reading(0), m_factory(NULL), m_flags(0), m_first(1), m_version(1) {}
    virtual ~Serializer() {}

    virtual void Unk8C(const char* name, Path& x) { SerializePath(name, x); }
    virtual void Unk84(const char* name, u32& x) { Unk80(name, x); }
    virtual void Unk50(const char* name, u32& x, u32 unk) { SerializeU32(name, x); }
    virtual bbool BeginCondition(u32 flags, u32 condition);

    // What an object with this size needs is added, unless it is part of
    // another object
    void BeginClass(u32 size, u32 alignment);

    u32 GetFlags() const { return m_flags; }

    bbool m_reading;
    ObjectFactory* m_factory;
    u32 m_flags;
    ObjectMemory m_memory;
    MemoryPosition m_size;  // the memory that the written objects need

protected:
    void Reset();

    bbool m_first;
    u32 m_version;
};

// The members of a class don't need their names in this version
template <class T>
inline void SerializeVector(Serializer& serializer, Vector<T>& x, u32 flags)
{
    if (serializer.IsDescribing())
    {
        if (serializer.BeginType(T::GetTypeName(), 0))
        {
            T element;
            element.Serialize(serializer, flags);
        }
        serializer.DescribeArray(NULL, 1, T::GetTypeName(), 0, 0);
    }
    else
    {
        serializer.DescribeArray(NULL, 1, T::GetTypeName(), 0, 0);
        if (serializer.m_reading)
        {
            u32 count;
            if (serializer.ReadCount(NULL, count))
            {
                serializer.m_memory.SetVector(x, count);
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        x[i].Serialize(serializer, flags);
                        serializer.EndObject();
                    }
                }
            }
        }
        else
        {
            u32 count = u32(x.size());
            serializer.WriteCount(NULL, count);
            if (count)
            {
                serializer.m_size.Add(count * sizeof(T), __alignof__(T));
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        x[i].Serialize(serializer, flags);
                        serializer.EndObject();
                    }
                }
            }
        }
    }
}

inline void SerializeNumber(Serializer& serializer, f32& x) { serializer.SerializeF32("VAL", x); }
inline void SerializeNumber(Serializer& serializer, s32& x) { serializer.SerializeS32("VAL", x); }

// Elements without members
template <class T>
inline void SerializeNumbers(Serializer& serializer, Vector<T>& x)
{
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    SerializeNumber(serializer, x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        serializer.m_size.Add(count * sizeof(T), __alignof__(T));
        for (u32 i = 0; i < count; ++i)
        {
            if (serializer.BeginItem(NULL, i))
            {
                SerializeNumber(serializer, x[i]);
                serializer.EndObject();
            }
        }
    }
}

inline void SerializeNumbers(Serializer& serializer, Vector<u16>& x)
{
    serializer.DescribeArray(NULL, 1, "ushort", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeU16("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(u16), 2);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeU16("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

inline void SerializeNumbers(Serializer& serializer, Vector<u32>& x)
{
    serializer.DescribeArray(NULL, 1, "uint", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeU32("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(u32), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeU32("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

inline void SerializeNumbers(Serializer& serializer, Vector<s32>& x)
{
    serializer.DescribeArray(NULL, 1, "int", 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeS32("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(s32), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeS32("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

// The names of something
inline void SerializeIds(Serializer& serializer, Vector<StringId>& x)
{
    serializer.DescribeArray(NULL, 1, StringId::GetTypeName(), 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeId("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(StringId), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeId("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

// Where objects are
inline void SerializePaths(Serializer& serializer, Vector<ObjectPath>& x)
{
    serializer.DescribeArray(NULL, 1, ObjectPath::GetTypeName(), 0, 0);
    if (serializer.m_reading)
    {
        u32 count;
        if (serializer.ReadCount(NULL, count))
        {
            serializer.m_memory.SetVector(x, count);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeObjectPath("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
    else
    {
        u32 count = u32(x.size());
        serializer.WriteCount(NULL, count);
        if (count)
        {
            serializer.m_size.Add(count * sizeof(ObjectPath), 4);
            for (u32 i = 0; i < count; ++i)
            {
                if (serializer.BeginItem(NULL, i))
                {
                    serializer.SerializeObjectPath("VAL", x[i]);
                    serializer.EndObject();
                }
            }
        }
    }
}

// A member with members of its own
template <class T>
inline void SerializeMember(Serializer& serializer, T& x, u32 flags)
{
    if (serializer.IsDescribing())
    {
        if (serializer.BeginType(T::GetTypeName(), 0))
            x.Serialize(serializer, flags);
        serializer.DescribeObject(NULL, T::GetTypeName(), 0, 0);
    }
    else if (serializer.BeginObject(NULL))
    {
        x.Serialize(serializer, flags);
        serializer.EndObject();
    }
}

// Objects of one class that belong to the vector. Those that it has already are
// kept
template <class T>
inline void SerializePointers(Serializer& serializer, Vector<T*>& x, u32 flags)
{
    if (serializer.IsDescribing())
    {
        if (serializer.BeginType(T::GetTypeName(), 0))
        {
            T element;
            element.Serialize(serializer, flags);
        }
        serializer.DescribeArray(NULL, 1, T::GetTypeName(), 0, 0);
    }
    else
    {
        serializer.DescribeArray(NULL, 1, T::GetTypeName(), 0, 0);
        if (serializer.m_reading)
        {
            u32 count;
            if (serializer.ReadCount(NULL, count))
            {
                u32 oldCount = x.size();
                for (u32 i = count; i < oldCount; ++i)
                {
                    delete x[i];
                    x[i] = NULL;
                }
                serializer.m_memory.SetVector(x, count);
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        T* object = x[i];
                        if (i >= oldCount)
                            object = serializer.m_memory.New<T>();
                        object->Serialize(serializer, flags);
                        serializer.EndObject();
                        x[i] = object;
                    }
                }
            }
        }
        else
        {
            u32 count = u32(x.size());
            serializer.WriteCount(NULL, count);
            if (count)
            {
                serializer.m_size.Add(count * sizeof(T*), 4);
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        serializer.m_size.Add(sizeof(T), 4);
                        x[i]->Serialize(serializer, flags);
                        serializer.EndObject();
                    }
                }
            }
        }
    }
}

// An object of a class that is known from an id before it
template <class T>
inline void SerializeObject(Serializer& serializer, T*& x, ObjectFactory* factory, u32 flags)
{
    if (serializer.IsDescribing())
        serializer.DescribeObject(NULL, T::GetTypeName(), 1, 0);
    else
    {
        if (!factory)
            factory = serializer.m_factory;
        serializer.DescribeFactory(NULL, factory, 0);
        if (serializer.m_reading)
        {
            if (serializer.BeginObject(NULL))
            {
                StringId id;
                serializer.SerializeName(id);
                if (id.IsValid())
                {
                    const ObjectFactory::Entry* entry = factory->Find(id.Get());
                    if (entry)
                    {
                        if (x)
                        {
                            if (id.Get() == x->GetClassId())
                                goto created;
                        }
                        delete x;
                        x = NULL;
                        x = static_cast<T*>(serializer.m_memory.CreateObject(*entry));
                    }
                    created:
                    if (x)
                        x->Serialize(serializer, flags);
                }
                else
                {
                    delete x;
                    x = NULL;
                }
                serializer.EndObject();
            }
        }
        else if (serializer.BeginObject(NULL))
        {
            if (x)
            {
                StringId id(x->GetClassId());
                serializer.SerializeName(id);
                const ObjectFactory::Entry* entry = factory->Find(x->GetClassId());
                serializer.m_size.Add(entry->m_size, entry->m_alignment);
                x->Serialize(serializer, flags);
            }
            else
            {
                StringId id;
                serializer.SerializeName(id);
            }
            serializer.EndObject();
        }
    }
}

// The same for all elements of a vector
template <class T>
inline void SerializeObjects(Serializer& serializer, Vector<T*>& x, ObjectFactory* factory, u32 flags)
{
    if (serializer.IsDescribing())
        serializer.DescribeArray(NULL, 1, T::GetTypeName(), 0, 0);
    else
    {
        if (!factory)
            factory = serializer.m_factory;
        serializer.DescribeFactory(NULL, factory, 1);
        if (serializer.m_reading)
        {
            u32 count;
            if (serializer.ReadCount(NULL, count))
            {
                for (u32 i = count; i < x.size(); ++i)
                {
                    delete x[i];
                    x[i] = NULL;
                }
                u32 item = 0;
                serializer.m_memory.SetVector(x, count);
                for (u32 i = 0; i < count; ++i, ++item)
                {
                    if (serializer.BeginItem(NULL, item))
                    {
                        StringId id;
                        serializer.SerializeName(id);
                        const ObjectFactory::Entry* entry = factory->Find(id.Get());
                        T* object = x[i];
                        if (object)
                        {
                            if (object->GetClassId() == id.Get())
                                goto created;
                        }
                        delete object;
                        object = NULL;
                        if (id.IsValid() && entry)
                            object = static_cast<T*>(serializer.m_memory.CreateObject(*entry));
                        created:
                        if (object)
                        {
                            object->Serialize(serializer, flags);
                            x[i] = object;
                        }
                        else
                        {
                            x.RemoveAt(i);
                            --i;
                            --count;
                        }
                        serializer.EndObject();
                    }
                }
            }
        }
        else
        {
            u32 count = u32(x.size());
            serializer.WriteCount(NULL, count);
            if (count)
            {
                serializer.m_size.Add(count * sizeof(T*), 4);
                for (u32 i = 0; i < count; ++i)
                {
                    if (serializer.BeginItem(NULL, i))
                    {
                        T* object = x[i];
                        if (object)
                        {
                            StringId id(object->GetClassId());
                            serializer.SerializeName(id);
                            const ObjectFactory::Entry* entry = factory->Find(object->GetClassId());
                            serializer.m_size.Add(entry->m_size, entry->m_alignment);
                            object->Serialize(serializer, flags);
                        }
                        serializer.EndObject();
                    }
                }
            }
        }
    }
}

// A member that isn't always there
template <class T>
inline void SerializeOptional(Serializer& serializer, T*& x, u32 flags)
{
    if (serializer.IsDescribing())
    {
        if (serializer.BeginType(T::GetTypeName(), 0))
        {
            T object;
            object.Serialize(serializer, flags);
        }
        serializer.DescribeObject(NULL, T::GetTypeName(), 0, 1);
    }
    else if (serializer.m_reading)
    {
        bbool exists = 0;
        if (serializer.GetFlags() & Serializer::Flag_Unk1)
            serializer.SerializeS32("read", exists);
        else
            exists = serializer.BeginObject(NULL);
        if (exists)
        {
            if (!x)
                x = serializer.m_memory.New<T>();
            x->Serialize(serializer, flags);
            serializer.EndObject();
        }
        else if (x)
        {
            delete x;
            x = NULL;
        }
    }
    else
    {
        bbool exists = 0;
        if (x)
        {
            exists = 1;
            if (serializer.GetFlags() & Serializer::Flag_Unk1)
                serializer.SerializeS32("read", exists);
            if (serializer.BeginObject(NULL))
            {
                serializer.m_size.Add(sizeof(T), 4);
                x->Serialize(serializer, flags);
                serializer.EndObject();
            }
        }
        else
        {
            exists = 0;
            if (serializer.GetFlags() & Serializer::Flag_Unk1)
                serializer.SerializeS32("read", exists);
        }
    }
}

// Keeps the members in an archive, without their names
class BinarySerializer : public Serializer {
public:
    BinarySerializer() : m_archive(NULL), m_ownsArchive(0) { m_flags |= Flag_Unk1 | Flag_Unk10; }
    virtual ~BinarySerializer();

    virtual bbool BeginItem(const char* name, u32 index) { return 1; }
    virtual void EndObject() {}
    virtual void SerializeBool(const char* name, bbool& x);
    virtual void SerializeS8(const char* name, s8& x);
    virtual void SerializeU8(const char* name, u8& x);
    virtual void SerializeS16(const char* name, s16& x);
    virtual void SerializeS32(const char* name, s32& x);
    virtual void SerializeU16(const char* name, u16& x);
    virtual void SerializeU32(const char* name, u32& x);
    virtual void SerializeU64(const char* name, u64& x);
    virtual void SerializeF32(const char* name, f32& x);
    virtual void SerializeF64(const char* name, f64& x);
    virtual void Unk60(const char* name, u8& x);
    virtual void SerializeVec2(const char* name, Vec2& x);
    virtual void SerializeVec3(const char* name, Vec3& x);
    virtual void SerializeMatrix44(const char* name, Matrix44& x);
    virtual void SerializeObjectPath(const char* name, ObjectPath& x);
    virtual void SerializeColor(const char* name, Color& x);
    virtual void SerializeColorInteger(const char* name, ColorInteger& x);
    virtual void SerializeString(const char* name, String8& x);
    virtual void Unk80(const char* name, u32& x);
    virtual void SerializePath(const char* name, Path& x);
    virtual void SerializePathPointer(const char* name, PathPointer& x);
    virtual void Unk94() {}
    virtual void SerializeId(const char* name, StringId& x);
    virtual void Unk9C(const char* name, u32& x);
    virtual void UnkA0(const char* name, u32& x);
    virtual void UnkA4(const char* name, u32& x);
    virtual void SerializeArchive(const char* name, Archive& x);
    virtual void BeginEnum(const char* name, u32& x);
    virtual void DescribeEnumValue(u32 value, const char* name) {}
    virtual void EndEnum() {}
    virtual bbool ReadCount(const char* name, u32& count);
    virtual bbool WriteCount(const char* name, u32 count);
    virtual void Init(Archive* archive, bbool owned, void* memory);

    void StartReading();

protected:
    Archive* m_archive;
    bbool m_ownsArchive;
};

// Also keeps how much memory the objects need, so that all of them can be read
// into one block
class BlockSerializer : public BinarySerializer {
public:
    BlockSerializer();
    virtual ~BlockSerializer();

    virtual void SerializeString(const char* name, String8& x);
    virtual void SerializePath(const char* name, Path& x);
    virtual void Init(Archive* archive, bbool owned, void* memory);

    void Finish();
    void* GetBlock() const { return m_block; }

private:
    void* m_block;
    s32 m_start;
    bbool m_finished;
};

// Writes the members of an object, and reads them into another one
template <class T>
void CopyObject(T& from, T& to, u32 writeFlags, u32 readFlags)
{
    Archive archive(sizeof(T), 0, 0);
    BinarySerializer serializer;
    serializer.Init(&archive, 0, NULL);
    from.Serialize(serializer, writeFlags);
    serializer.StartReading();
    to.Serialize(serializer, readFlags);
}

template <class T>
void CopyObject(T& from, T& to)
{
    CopyObject(from, to, 0x80, 0x40);
}

}  // namespace engine

#endif  // ENGINE_SERIALIZER_H

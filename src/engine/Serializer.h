#ifndef ENGINE_SERIALIZER_H
#define ENGINE_SERIALIZER_H

#include "Vector.h"

namespace engine {

class Archive;
class ObjectFactory;
class ObjectPath;
class Path;
class PathPointer;
class String8;
class StringId;
class Unk11117C;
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

private:
    u8* m_data;
};

template <class T>
void ObjectMemory::SetVector(Vector<T>& x, u32 count)
{
    if (m_data)
    {
        if (count)
        {
            Align(4);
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

    virtual void Unk0C() {}
    virtual void Unk10() {}
    virtual void Unk14(const char* name, u32 unk) {}
    virtual void Unk18(const char* name, u32 unk) {}
    virtual void Unk1C() {}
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
    virtual void Unk50(const char* name, u32& x) = 0;
    virtual void SerializeU64(const char* name, u64& x) = 0;
    virtual void SerializeF32(const char* name, f32& x) = 0;
    virtual void SerializeF64(const char* name, f64& x) = 0;
    virtual void Unk60(const char* name, u8& x) = 0;
    virtual void SerializeVec2(const char* name, Vec2& x) = 0;
    virtual void SerializeVec3(const char* name, Vec3& x) = 0;
    virtual void Unk6C(const char* name, void* x) = 0;
    virtual void SerializeObjectPath(const char* name, ObjectPath& x) = 0;
    virtual void Unk74(const char* name, void* x) = 0;
    virtual void Unk78(const char* name, void* x) = 0;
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
    virtual void UnkAC(const char* name, u32& x) = 0;
    virtual void UnkB0(const char* name, u32& x) { UnkAC(name, x); }
    virtual void UnkB4() {}
    virtual void UnkB8() = 0;
    virtual void UnkBC(const char* name, u32& x) = 0;
    virtual void UnkC0(const char* name, u32& x) { UnkAC(name, x); }
    virtual void UnkC4(const char* name, u32& x) { UnkBC(name, x); }
    virtual void UnkC8() {}
    virtual void UnkCC() {}
    virtual void SerializeName(StringId& x) { SerializeId("NAME", x); }
    virtual void SerializeName(String8& x) { SerializeString("NAME", x); }
    // Whether members are used that depend on the flags
    virtual bbool BeginCondition(u32 flags, u32 condition) = 0;
    virtual void EndCondition() {}
    virtual void UnkE0() {}
    virtual void UnkE4() {}
    virtual void DescribeFactory(const char* name, ObjectFactory* factory, u32 unk) {}
    virtual void DescribeArray(const char* name, u32 unk1, const char* type, u32 unk2, u32 unk3) {}
    virtual void DescribeObject(const char* name, const char* type, u32 unk1, u32 unk2) {}
    virtual bbool ReadCount(const char* name, u32& count) = 0;
    virtual bbool WriteCount(const char* name, u32 count) = 0;
};

// What the formats have in common
class Serializer : public SerializerInterface {
public:
    enum Flag {
        Flag_Unk1 = 0x1,
        Flag_WriteSizes = 0x8,
        Flag_Unk10 = 0x10,
        Flag_Unk20 = 0x20
    };

    enum Condition {
        Condition_Unk100 = 0x100,
        Condition_Unk200 = 0x200,
        Condition_Unk400 = 0x400,
        Condition_Data = 0xC3
    };

    Serializer() : m_reading(0), m_factory(NULL), m_flags(0), m_first(1), m_version(1) {}
    virtual ~Serializer() {}

    virtual void Unk8C(const char* name, Path& x) { SerializePath(name, x); }
    virtual void Unk84(const char* name, u32& x) { Unk80(name, x); }
    virtual void Unk50(const char* name, u32& x) { SerializeU32(name, x); }
    virtual bbool BeginCondition(u32 flags, u32 condition);

    // What an object with this size needs is added, unless it is part of
    // another object
    void BeginClass(u32 size, u32 alignment);
    void AddSize(u32 size, u32 alignment)
    {
        m_size.Align(alignment);
        m_size.Add(size);
    }

    bbool IsReading() const { return m_reading; }
    ObjectMemory& GetMemory() { return m_memory; }

protected:
    void Reset();

    bbool m_reading;
    ObjectFactory* m_factory;
    u32 m_flags;
    ObjectMemory m_memory;
    MemoryPosition m_size;  // the memory that the written objects need
    bbool m_first;
    u32 m_version;
};

// The members of a class don't need their names in this version
#define SERIALIZE_VECTOR(serializer, x, Type, flags)                                                                   \
    if (serializer.IsDescribing())                                                                                     \
    {                                                                                                                  \
        if (serializer.BeginType(Type::GetTypeName(), 0))                                                              \
        {                                                                                                              \
            Type element;                                                                                              \
            element.Serialize(serializer, flags);                                                                      \
        }                                                                                                              \
        serializer.DescribeArray(NULL, 1, Type::GetTypeName(), 0, 0);                                                  \
    }                                                                                                                  \
    else                                                                                                               \
    {                                                                                                                  \
        serializer.DescribeArray(NULL, 1, Type::GetTypeName(), 0, 0);                                                  \
        if (serializer.IsReading())                                                                                    \
        {                                                                                                              \
            u32 count;                                                                                                 \
            if (serializer.ReadCount(NULL, count))                                                                     \
            {                                                                                                          \
                serializer.GetMemory().SetVector(x, count);                                                            \
                for (u32 i = 0; i < count; ++i)                                                                        \
                {                                                                                                      \
                    if (serializer.BeginItem(NULL, i))                                                                 \
                    {                                                                                                  \
                        x[i].Serialize(serializer, flags);                                                             \
                        serializer.EndObject();                                                                        \
                    }                                                                                                  \
                }                                                                                                      \
            }                                                                                                          \
        }                                                                                                              \
        else                                                                                                           \
        {                                                                                                              \
            u32 count = x.size();                                                                                      \
            serializer.WriteCount(NULL, x.size());                                                                     \
            if (count)                                                                                                 \
            {                                                                                                          \
                serializer.AddSize(count * sizeof(Type), 4);                                                               \
                for (u32 i = 0; i < count; ++i)                                                                        \
                {                                                                                                      \
                    if (serializer.BeginItem(NULL, i))                                                                 \
                    {                                                                                                  \
                        x[i].Serialize(serializer, flags);                                                             \
                        serializer.EndObject();                                                                        \
                    }                                                                                                  \
                }                                                                                                      \
            }                                                                                                          \
        }                                                                                                              \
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
    virtual void Unk6C(const char* name, void* x);
    virtual void SerializeObjectPath(const char* name, ObjectPath& x);
    virtual void Unk74(const char* name, void* x);
    virtual void Unk78(const char* name, void* x);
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
    virtual void UnkAC(const char* name, u32& x);
    virtual void UnkB8() {}
    virtual void UnkBC(const char* name, u32& x) {}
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

}  // namespace engine

#endif  // ENGINE_SERIALIZER_H

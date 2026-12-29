#include "Archive.h"
#include "ObjectPath.h"
#include "Path.h"
#include "Serializer.h"
#include "Vec.h"

namespace engine {

BinarySerializer::~BinarySerializer()
{
    if (m_ownsArchive)
    {
        delete m_archive;
        m_archive = NULL;
    }
}

void BinarySerializer::Init(Archive* archive, bbool owned, void* memory)
{
    if (m_archive && m_ownsArchive)
    {
        delete m_archive;
        m_archive = NULL;
    }
    Reset();
    m_archive = archive;
    m_ownsArchive = owned;
    if (archive->IsReading())
        m_reading = 1;
    else
        m_reading = 0;
    SerializeU32("dataVersion", m_version);
}

// Reads what has just been written
void BinarySerializer::StartReading()
{
    m_archive->StartReading();
    SerializeU32("dataVersion", m_version);
    m_reading = 1;
}

void BinarySerializer::SerializeBool(const char* name, bbool& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeS8(const char* name, s8& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeU8(const char* name, u8& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeS16(const char* name, s16& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeU16(const char* name, u16& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeS32(const char* name, s32& x) { m_archive->Serialize(reinterpret_cast<u32&>(x)); }
void BinarySerializer::SerializeU32(const char* name, u32& x) { m_archive->Serialize(x); }
void BinarySerializer::SerializeU64(const char* name, u64& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeF32(const char* name, f32& x) { m_archive->Serialize(reinterpret_cast<u32&>(x)); }
void BinarySerializer::SerializeF64(const char* name, f64& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::Unk60(const char* name, u8& x) { m_archive->SerializeBytes(x); }
void BinarySerializer::SerializeString(const char* name, String8& x) { x.Serialize(*m_archive); }

void BinarySerializer::SerializeVec2(const char* name, Vec2& x) { x.Serialize(*m_archive); }

void BinarySerializer::SerializeVec3(const char* name, Vec3& x) { x.Serialize(*m_archive); }

extern "C" {
void fn_801363B4(void* x, Archive& archive);
void fn_80117908(void* x, Archive& archive);
void fn_80117B3C(void* x, Archive& archive);
}

void BinarySerializer::Unk6C(const char* name, void* x) { fn_801363B4(x, *m_archive); }

void BinarySerializer::SerializeObjectPath(const char* name, ObjectPath& x)
{
    if (IsDescribing())
    {
        if (BeginType(ObjectPath::GetTypeName(), 0))
            x.Serialize(*this, 0);
        DescribeObject(name, ObjectPath::GetTypeName(), 0, 0);
    }
    else if (BeginObject(name))
    {
        x.Serialize(*this, 0);
        EndObject();
    }
}

void BinarySerializer::Unk74(const char* name, void* x) { fn_80117908(x, *m_archive); }
void BinarySerializer::Unk78(const char* name, void* x) { fn_80117B3C(x, *m_archive); }
void BinarySerializer::Unk80(const char* name, u32& x) { m_archive->Serialize(x); }
void BinarySerializer::SerializePath(const char* name, Path& x) { x.Serialize(*m_archive); }

void BinarySerializer::SerializePathPointer(const char* name, PathPointer& x)
{
    Path path;
    if (!m_reading)
        path = x.Get();
    path.Serialize(*m_archive);
    if (m_reading)
        x.Set(path);
}

void BinarySerializer::SerializeId(const char* name, StringId& x) { m_archive->Serialize(reinterpret_cast<u32&>(x)); }
void BinarySerializer::Unk9C(const char* name, u32& x) { m_archive->Serialize(x); }
void BinarySerializer::UnkA0(const char* name, u32& x) { m_archive->Serialize(x); }

void BinarySerializer::UnkA4(const char* name, u32& x)
{
    u32 value;
    if (m_reading)
    {
        m_archive->Serialize(value);
        x = value;
    }
    else
    {
        value = x;
        m_archive->Serialize(value);
    }
}

void BinarySerializer::SerializeArchive(const char* name, Archive& x) { x.Serialize(*m_archive); }
void BinarySerializer::UnkAC(const char* name, u32& x) { m_archive->Serialize(x); }

bbool BinarySerializer::ReadCount(const char* name, u32& count)
{
    count = 0;
    m_archive->Serialize(count);
    return 1;
}

bbool BinarySerializer::WriteCount(const char* name, u32 count)
{
    m_archive->Serialize(count);
    return 1;
}

}  // namespace engine

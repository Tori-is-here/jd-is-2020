// The game was made with a limit on how deep functions are inlined
#pragma inline_depth(5)

#include "Archive.h"

#include "Map.h"

namespace engine {

// The objects that were read from an archive, by the numbers they were saved
// with
class PointerTable {
public:
    PointerTable(Archive* archive);

    void* Get(u32 id);
    void Add(void* p);

private:
    typedef Map<u32, u32> Objects;

    Objects m_objects;
    Archive* m_archive;
    bbool m_reading;
};

Archive::Archive(bbool reading) : m_data(NULL), m_position(0), m_capacity(0), m_pointers(NULL)
{
    Init(0, 0, reading);
}

Archive::Archive(const void* data, u32 size) : m_data(NULL), m_position(0), m_capacity(0), m_pointers(NULL)
{
    Init(size, size, 1);
    CopyMemory(m_data, data, size);
}

Archive::Archive(u32 capacity, u32 size, bbool reading) : m_data(NULL), m_position(0), m_capacity(0), m_pointers(NULL)
{
    Init(capacity, size, reading);
}

Archive::Archive(const Archive& x) { *this = x; }

Archive::~Archive()
{
    delete m_pointers;
    m_pointers = NULL;
    delete[] m_data;
    m_data = NULL;
}

void Archive::Init(u32 capacity, u32 size, bbool reading)
{
    Reserve(capacity);
    m_size = size;
    m_reading = reading;
}

Archive& Archive::operator=(const Archive& x)
{
    m_reading = x.m_reading;
    m_position = x.m_position;
    m_size = x.m_size;
    m_capacity = x.m_capacity;
    m_pointers = NULL;
    if (x.m_data)
    {
        m_data = new (MemoryId_Archive) u8[x.m_capacity];
        CopyMemory(m_data, x.m_data, x.m_capacity);
    }
    else
        m_data = NULL;
    return *this;
}

void Archive::Reserve(u32 capacity)
{
    if (m_capacity == 0)
    {
        if (capacity)
            m_data = new (MemoryId_Archive) u8[capacity];
    }
    else if (capacity)
    {
        u8* data = new (MemoryId_Archive) u8[capacity];
        if (m_data)
        {
            CopyMemory(data, m_data, m_size);
            delete[] m_data;
            m_data = NULL;
        }
        m_data = data;
    }
    else
    {
        delete[] m_data;
        m_data = NULL;
    }
    m_capacity = capacity;
}

void Archive::CreatePointerTable() { m_pointers = new (MemoryId_Archive) PointerTable(this); }

void Archive::AddPointer(void* p) { m_pointers->Add(p); }

void Archive::SerializePointer(void*& p)
{
    if (m_reading)
    {
        u32 id = reinterpret_cast<u32>(p);
        Serialize(id);
        p = m_pointers->Get(id);
    }
    else
    {
        u32 id = reinterpret_cast<u32>(p);
        Serialize(id);
    }
}

void Archive::Serialize(Archive& archive)
{
    m_reading = archive.m_reading;
    if (archive.IsReading())
    {
        archive.Serialize(reinterpret_cast<u32&>(m_size));
        delete[] m_data;
        m_data = NULL;
        m_pointers = NULL;
        m_position = 0;
        m_capacity = m_size;
        m_data = new (MemoryId_Archive) u8[m_size];
        archive.Read(m_data, m_size);
    }
    else
    {
        archive.Serialize(reinterpret_cast<u32&>(m_size));
        archive.Write(m_data, m_size);
    }
}

PointerTable::PointerTable(Archive* archive) : m_archive(archive) { m_reading = archive->IsReading(); }

void* PointerTable::Get(u32 id)
{
    Objects::Iterator i = m_objects.Find(id);
    if (i == m_objects.GetEnd())
        return NULL;
    return reinterpret_cast<void*>(i->m_second);
}

void PointerTable::Add(void* p)
{
    if (m_reading)
    {
        u32 id = 0;
        m_archive->Serialize(id);
        m_objects[id] = reinterpret_cast<u32>(p);
    }
    else
    {
        u32 id = reinterpret_cast<u32>(p);
        m_archive->Serialize(id);
    }
}

}  // namespace engine

#include "Archive.h"
#include "Path.h"
#include "Serializer.h"

namespace engine {

BlockSerializer::BlockSerializer() : m_block(NULL), m_start(0), m_finished(0) { m_flags |= Flag_WriteSizes; }

BlockSerializer::~BlockSerializer() { Finish(); }

void BlockSerializer::Init(Archive* archive, bbool owned, void* memory)
{
    BinarySerializer::Init(archive, owned, NULL);
    m_start = archive->GetPosition();
    u32 size;
    if (archive->IsReading())
    {
        archive->Serialize(size);
        m_reading = 1;
        if (memory)
            m_block = memory;
        else
            m_block = operator new(size, MemoryId_Serializer);
    }
    else
    {
        // The size isn't known yet
        size = 0;
        archive->Serialize(size);
        m_reading = 0;
        m_block = NULL;
    }
    m_memory.Set(m_block);
    m_finished = 0;
}

void BlockSerializer::Finish()
{
    if (m_archive && !m_reading && !m_finished)
    {
        u32 size = m_size.Get();
        m_archive->SetPosition(m_start);
        m_archive->Serialize(size);
        m_finished = 1;
    }
    m_block = NULL;
}

void BlockSerializer::SerializeString(const char* name, String8& x)
{
    if (m_reading)
    {
        u32 length;
        m_archive->Serialize(length);
        m_memory.SetText(x, length);
        if (length)
        {
            m_archive->SerializeBytes(x.GetData(), length);
            char* text = x.GetData();
            text[length] = '\0';
        }
    }
    else
    {
        u32 length = x.GetLength();
        m_archive->Serialize(length);
        if (length)
        {
            m_size.Add(length + 1, 1);
            m_archive->SerializeBytes(x.GetData(), length);
        }
    }
}

void BlockSerializer::SerializePath(const char* name, Path& x)
{
    SerializeString(name, x.GetName());
    x.SerializeDirectory(*m_archive);
}

}  // namespace engine

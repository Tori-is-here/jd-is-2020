#include "LogWriter.h"
#include "GameLog.h"

namespace engine {

MemoryWriter::MemoryWriter(void* data, u32 size) : m_data(static_cast<u8*>(data)), m_size(size) { Reset(); }

void MemoryWriter::Reset() { m_position = 0; }

bbool MemoryWriter::Write(const void* data, u32 size)
{
    if (m_position + size > m_size)
        return 0;
    CopyMemory(m_data + m_position, data, size);
    m_position += size;
    return 1;
}

FileWriter::FileWriter() : m_open(false) {}

FileWriter::~FileWriter() { Close(); }

bool FileWriter::Open(const Path& path)
{
    m_open = m_file.Open(path, FileMode_Create | FileMode_Write, 0) == 1;
    return m_open;
}

void FileWriter::Close()
{
    m_file.Close();
    m_open = false;
}

bool FileWriter::Write(const void* data, u32 size) { return m_file.Write(data, size) == 1; }

BufferedWriter::BufferedWriter() : m_memory(m_buffer, c_bufferSize) {}

BufferedWriter::~BufferedWriter() {}

bool BufferedWriter::Open(const Path& path) { return m_writer->Open(path); }

bbool BufferedWriter::Write(const void* data, u32 size)
{
    if (m_memory.GetSize() + size > c_flushSize)
        Flush();
    if (size > c_flushSize)
        return m_writer->Write(data, size);
    return m_memory.Write(data, size) == 1;
}

void BufferedWriter::Flush()
{
    m_writer->Write(m_memory.GetData(), m_memory.GetSize());
    m_memory.Reset();
}

void BufferedWriter::Close()
{
    Flush();
    m_writer->Close();
}

bool CompressedFileWriter::Open(const Path& path)
{
    GameLog::Get()->Pause();
    m_compressed = gzopen(path.ToString().CStr(), "wb");
    GameLog::Get()->Resume();
    m_open = m_compressed != NULL;
    return m_open;
}

bool CompressedFileWriter::Write(const void* data, u32 size)
{
    GameLog::Get()->Pause();
    gzwrite(m_compressed, data, size);
    GameLog::Get()->Resume();
    return true;
}

void CompressedFileWriter::Close()
{
    GameLog::Get()->Pause();
    gzclose(m_compressed);
    GameLog::Get()->Resume();
    m_open = false;
}

}  // namespace engine

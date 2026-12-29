#ifndef ENGINE_LOG_WRITER_H
#define ENGINE_LOG_WRITER_H

#include "File.h"

#include <zlib.h>

namespace engine {

class Writer {
public:
    virtual ~Writer() {}
    virtual bbool Write(const void* data, u32 size) = 0;
};

class MemoryWriter : public Writer {
public:
    MemoryWriter(void* data, u32 size);
    virtual ~MemoryWriter() {}
    virtual bbool Write(const void* data, u32 size);

    __declspec(weak) void Reset();
    const void* GetData() const { return m_data; }
    u32 GetSize() const { return m_position; }

private:
    u8* m_data;
    u32 m_position;
    u32 m_size;
};

class FileWriter {
public:
    FileWriter();
    virtual ~FileWriter();
    virtual bool Write(const void* data, u32 size);
    virtual bool Open(const Path& path);
    virtual void Close();

protected:
    bool m_open;
    File m_file;
};

class CompressedFileWriter : public FileWriter {
public:
    CompressedFileWriter() : m_compressed(NULL) {}
    virtual bool Write(const void* data, u32 size);
    virtual bool Open(const Path& path);
    virtual void Close();

private:
    gzFile m_compressed;
};

// Collects what is written, so that the file gets it in large pieces
class BufferedWriter : public Writer {
public:
    BufferedWriter();
    virtual ~BufferedWriter();
    virtual bbool Write(const void* data, u32 size);
    virtual bool Open(const Path& path);

    void Flush();
    void Close();

protected:
    static const u32 c_flushSize = 0xFC00;
    static const u32 c_bufferSize = 0x11800;

    FileWriter* m_writer;
    MemoryWriter m_memory;
    u8 m_buffer[c_bufferSize];
};

}  // namespace engine

#endif  // ENGINE_LOG_WRITER_H

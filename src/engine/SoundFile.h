#ifndef ENGINE_SOUND_FILE_H
#define ENGINE_SOUND_FILE_H

#include "EngineTypes.h"
#include "Path.h"
#include "SoundStream.h"

namespace engine {

class BaseFile;

// The names in this file are guesses, except those of the parts of a sound file

// The parts that a sound file can have
extern const char c_formatPart[];      // "fmt "
extern const char c_stereoDataPart[];  // "datS"
extern const char c_markerPart[];      // "MARK"
extern const char c_textPart[];        // "STRG"
extern const char c_leftDspPart[];     // "dspL"
extern const char c_rightDspPart[];    // "dspR"

extern const u32 c_soundMemoryKind;  // 4

// Memory that sound can be read to
class SoundMemory {
public:
    SoundMemory();
    virtual ~SoundMemory();

    void Allocate(u64 size, u32 kind, u32 heap);
    void Free();

    void* GetData() const { return m_data; }
    u64 GetSize() const { return m_size; }

private:
    u64 m_size;
    void* m_data;
    u32 m_kind;
    bool m_isOwned;
};

// Something that the bytes of a sound file can be read from
class SoundReader {
public:
    SoundReader();
    virtual ~SoundReader();
    virtual u64 Read(void* to, u64 size) = 0;
    virtual void Close() {}
    virtual s64 Seek(s64 offset, u32 origin) = 0;
    virtual u64 GetPosition() = 0;
    virtual u64 GetSize() = 0;

protected:
    bool m_isWriter;
};

// Opens what it reads from itself
class SoundPathReader : public SoundReader {
public:
    virtual ~SoundPathReader() {}
    virtual bbool Open(const char* path) = 0;
    virtual bbool Open(const Path& path) = 0;
};

// Reads from a file of the game
class SoundFileReader : public SoundPathReader {
public:
    SoundFileReader();
    virtual ~SoundFileReader();
    virtual u64 Read(void* to, u64 size);
    virtual void Close();
    virtual s64 Seek(s64 offset, u32 origin);
    virtual u64 GetPosition();
    virtual u64 GetSize();
    virtual bbool Open(const char* path);
    virtual bbool Open(const Path& path);

    // What to read later
    void SetPath(const Path& path);

private:
    Path m_path;     // what is opened when something is read
    s64 m_position;  // where it starts then
    BaseFile* m_file;
    u64 m_size;
};

// Writes to a file. It is a reader, too, whose Read writes the bytes
class SoundFileWriter : public SoundPathReader {
public:
    SoundFileWriter();
    virtual ~SoundFileWriter();
    virtual u64 Read(void* to, u64 size);
    virtual void Close();
    virtual s64 Seek(s64 offset, u32 origin);
    virtual u64 GetPosition();
    virtual u64 GetSize();
    virtual bbool Open(const char* path);
    virtual bbool Open(const Path& path);

private:
    BaseFile* m_file;
    u64 m_size;
};

// What a sound file starts with
struct SoundFileHeader {
    u8 m_unk0[0x14];
    u32 m_dataStart;
    u32 m_partCount;
    u32 m_flags;
};

// The parts of a sound file, without the sound data
class SoundFile : public SoundFormat {
public:
    SoundFile(u32 kind);
    virtual ~SoundFile();
    virtual const void* GetHeader(const void* type);
    virtual u32 GetHeaderSize(const void* type);

    bbool Open(SoundReader& reader);
    // All of it
    bbool Load(SoundReader& reader);
    u32 GetDataStart();
    u32 GetDataSize();
    u32 GetSampleCount();

    const SoundFileHeader* GetFileHeader() const { return static_cast<const SoundFileHeader*>(m_header.GetData()); }

private:
    SoundMemory m_header;
    u32 m_kind;
    u32 m_heap;
    u64 m_fileSize;
};

// The marked positions of a sound
class SoundMarkers {
public:
    SoundMarkers(const void* data, u32 size);
    ~SoundMarkers();

    u32 GetPosition(u32 i);  // in samples
    u32 GetTextId(u32 i);
    u32 GetCount();

private:
    const void* m_data;
    u32 m_size;
};

// The texts of a sound file
class SoundTexts {
public:
    SoundTexts(const void* data, u32 size);
    ~SoundTexts();

    const char* Get(u32 id);

private:
    const char* m_data;
    u32 m_size;
};

}  // namespace engine

#endif  // ENGINE_SOUND_FILE_H

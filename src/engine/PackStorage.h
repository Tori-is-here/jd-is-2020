#ifndef ENGINE_PACK_STORAGE_H
#define ENGINE_PACK_STORAGE_H

#include "NandFile.h"

#include <algorithm>
#include <functional>
#include <string.h>
#include <utility>

namespace engine {

static const u16 c_noPackedFile = 0xFFFF;

struct PackedFile {
    PackedFile() { FillMemory(this, 0, sizeof(*this)); }

    bbool IsFree();

    char m_name[64];
    u32 m_size : 18;
    u32 m_capacity : 14;  // in 16 bytes, like the offset
    u32 m_offset : 20;
    u32 m_directory : 8;
    u32 m_isUsed : 1;
    u32 m_isOpen : 1;
    u32 m_unk44 : 2;
};

struct PackedDirectory {
    enum { c_maxFiles = 5 };

    PackedDirectory();

    void Clear();

    bbool IsFree();
    u16 GetFile(u32 index) const
    {
        if (index < c_maxFiles)
            return m_files[index];
        return 0xFFFF;
    }

    char m_name[32];
    u16 m_files[c_maxFiles];
};

// What the file starts with
struct PackHeader {
    enum {
        c_magic = 'JDPS',
        c_changing = '_DPS',  // while it is being written
        c_version = 2,
        c_directories = 30,
        c_files = 150
    };

    PackHeader() : m_magic(c_magic), m_version(c_version) {}

    u32 m_magic;
    u32 m_version;
    PackedDirectory m_directories[c_directories];
    PackedFile m_files[c_files];
    u8 m_pad2F24[0x1C];
};

// The files of a pack, in "ps.bin"
class PackStorage : public PackHeader {
public:
    PackStorage();

    bbool Open();
    void Close();
    bbool CreateDirectory(const char* name);
    bbool DeleteDirectory(const char* name);
    bbool GetDirectory(const char* name, const PackedDirectory*& directory) const;
    bbool NextDirectory(u32& index, const PackedDirectory*& directory) const;
    bbool FindFile(const char* path, const PackedFile*& file) const;
    bbool GetFile(u16 index, const PackedFile*& file) const;
    bbool OpenFile(const char* path, u32 mode, PackedFile*& file);
    bbool ReadFile(void* data, u32 size, u32 position, const PackedFile* file, u32& done);
    bbool WriteFile(const void* data, u32 size, u32 position, PackedFile* file, u32& done);
    bbool CloseFile(PackedFile* file);
    bbool DeleteFile(const char* path);
    static u32 GetStoredSize();

    bbool IsOpen() const { return m_isOpen; }
    const PackedDirectory* GetRoot() const { return &m_root; }

private:
    typedef std::pair<u32, u32> Block;  // offset and size

    bbool Create();
    bbool ReadHeader();
    bbool WriteHeader();
    bbool CloseFiles();
    bbool FindFreeDirectory(PackedDirectory*& directory);
    bbool FindDirectory(const char* name, const PackedDirectory*& directory) const;
    bbool FindDirectory(const char* name, PackedDirectory*& directory);
    bbool FindFile(const char* name, const PackedDirectory* directory, const PackedFile*& file) const;
    bbool FindFile(const char* name, PackedDirectory* directory, PackedFile*& file);
    static bbool CanOpen(const PackedFile* file, u32 mode);
    bbool CreateFile(const char* name, PackedDirectory* directory, u32 mode, PackedFile*& file);
    u8 GetIndex(const PackedDirectory* directory) const;
    u16 GetIndex(const PackedFile* file) const;
    bbool FindSpace(const PackedDirectory* directory, Block& block) const;
    bbool RemoveFile(PackedDirectory* directory, PackedFile* file);

    PackedDirectory m_root;
    NandFile m_file;
    bool m_isOpen;
};

}  // namespace engine

#endif  // ENGINE_PACK_STORAGE_H

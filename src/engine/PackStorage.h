#ifndef ENGINE_PACK_STORAGE_H
#define ENGINE_PACK_STORAGE_H

#include "NandFile.h"

#include <algorithm>
#include <functional>
#include <string.h>
#include <utility>

namespace engine {

struct PackedFile {
    PackedFile() { FillMemory(this, 0, sizeof(*this)); }

    bbool IsFree();
    bbool Create(const char* name, u32 offset, u32 capacity, u8 directory);
    bbool SetSize(u32 size);
    static u32 GetMaxName() { return sizeof(static_cast<PackedFile*>(0)->m_name) - 1; }
    u32 GetOffset() const { return m_offset * 16; }
    u32 GetCapacity() const { return m_capacity * 16; }
    u32 GetSize() const { return m_size; }
    bbool IsOpen() const { return m_isOpen; }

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
    static const u16 c_noFile;

    PackedDirectory();

    void Clear();
    static u32 GetMaxName() { return sizeof(static_cast<PackedDirectory*>(0)->m_name) - 1; }

    bbool IsFree();
    bbool Reset();
    bbool SetName(const char* name);
    bbool Add(u16 file);
    bbool Remove(u16 file);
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

    bbool IsValid() const { return m_magic == c_magic && m_version == c_version; }

    u32 m_magic;
    u32 m_version;
    PackedDirectory m_directories[c_directories];
    PackedFile m_files[c_files];
    u8 m_pad2F24[0x1C];
};

// Part of a pack: where it starts, and its size
typedef std::pair<u32, u32> PackBlock;

inline bbool Overlaps(const PackBlock& a, const PackBlock& b)
{
    return a.first + a.second > b.first && b.first + b.second > a.first;
}

inline bbool Contains(const PackBlock& a, const PackBlock& b)
{
    return a.first <= b.first && b.first + b.second <= a.first + a.second;
}

template <u32 N>
class PackBlockList {
public:
    PackBlockList() : m_size(0) {}

    PackBlock* begin() { return m_blocks; }
    PackBlock* end() { return m_blocks + m_size; }
    u32 size() const { return m_size; }
    PackBlock& operator[](u32 i) { return m_blocks[i]; }
    const PackBlock& operator[](u32 i) const { return m_blocks[i]; }
    void push_back(const PackBlock& block) { m_blocks[m_size++] = block; }

    void insert(u32 i, const PackBlock& block)
    {
        if (i == size())
            push_back(block);
        else
        {
            memmove(&m_blocks[i + 1], &m_blocks[i], (size() - i) * sizeof(PackBlock));
            ++m_size;
            m_blocks[i] = block;
        }
    }

private:
    PackBlock m_blocks[N];
    u32 m_size;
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
    typedef PackBlockList<PackedDirectory::c_maxFiles> UsedBlocks;
    typedef PackBlockList<PackedDirectory::c_maxFiles + 1> FreeBlocks;

    bbool Create();
    bbool ReadHeader();
    bbool WriteHeader();
    bbool CloseFiles();
    bbool FindFreeDirectory(PackedDirectory*& directory);
    bbool FindDirectory(const char* name, const PackedDirectory*& directory) const;
    bbool FindDirectory(const char* name, PackedDirectory*& directory);
    bbool FindFile(const char* name, const PackedDirectory* directory, const PackedFile*& file) const;
    bbool FindFile(const char* name, PackedDirectory* directory, PackedFile*& file);
    bbool CanOpen(const PackedFile* file, u32 mode) const;
    bbool CreateFile(const char* name, PackedDirectory* directory, u32 mode, PackedFile*& file);
    u8 GetIndex(const PackedDirectory* directory) const;
    u16 GetIndex(const PackedFile* file) const;
    bbool FindFreeFile(PackedFile*& file);
    bbool GetArea(const PackedDirectory* directory, PackBlock& area) const;
    bbool GetUsedBlocks(const PackedDirectory* directory, UsedBlocks& used) const;
    bbool GetFreeBlocks(const PackedDirectory* directory, UsedBlocks& used, FreeBlocks& free) const;
    bbool FindSpace(const PackedDirectory* directory, PackBlock& block) const;
    bbool RemoveFile(PackedDirectory* directory, PackedFile* file);

    static const u32 c_writeSize = 0x1000;

    PackedDirectory m_root;
    NandFile m_file;
    bool m_isOpen;
};

}  // namespace engine

#endif  // ENGINE_PACK_STORAGE_H

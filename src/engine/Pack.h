#ifndef ENGINE_PACK_H
#define ENGINE_PACK_H

#include "PackStorage.h"

namespace engine {

// What a pack tells of a file or a directory
struct PackEntry {
    char m_name[64];
    u32 m_size : 18;
    u32 m_isDirectory : 1;
    u32 m_unk40 : 13;
};

// One file that holds many. Checks the names, and leaves the rest to its storage
class Pack {
public:
    // A directory that is being listed
    struct Directory {
        Directory() : m_directory(NULL), m_index(0) {}

        const PackedDirectory* m_directory;
        u32 m_index;
    };

    Pack();
    ~Pack();

    static u32 GetStoredSize();
    bbool Open();
    void Close();
    bbool IsOpen() const;
    bbool GetEntry(const char* name, PackEntry& entry) const;
    bbool GetEntry(const PackedFile* file, PackEntry& entry) const;
    bbool GetEntry(Directory directory, PackEntry& entry) const;
    bbool CreateDirectory(const char* name);
    bbool OpenDirectory(const char* name, Directory& directory) const;
    bbool ReadDirectory(Directory& directory, PackEntry& entry) const;
    bbool CloseDirectory(Directory& directory) const;
    bbool DeleteDirectory(const char* name);
    bbool Open(const char* name, u32 mode, PackedFile*& file);
    bbool Read(void* data, u32 size, u32 position, const PackedFile* file, u32& done);
    bbool Write(const void* data, u32 size, u32 position, PackedFile* file, u32& done);
    bbool Close(PackedFile*& file);
    bbool Delete(const char* name);

private:
    bbool NextFile(bbool isValid, Directory& directory, const PackedFile*& file) const;

    PackStorage* m_storage;
};

extern Pack* g_pack;

inline Pack* GetPack() { return g_pack; }

}  // namespace engine

#endif  // ENGINE_PACK_H

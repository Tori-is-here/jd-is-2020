#ifndef ENGINE_PACK_H
#define ENGINE_PACK_H

#include "EngineTypes.h"

namespace engine {

// What a pack knows of a file
struct PackEntry {
    char m_name[64];
    u32 m_size : 18;
    u32 m_isDirectory : 1;
    u32 m_unk40 : 13;
};

// One file that holds many
class Pack {
public:
    struct Directory {
        Directory() : m_unk0(0), m_unk4(0) {}

        u32 m_unk0;
        u32 m_unk4;
    };

    bbool GetEntry(const char* name, PackEntry& entry);
    bbool GetEntry(u32 file, PackEntry& entry);
    bbool DirectoryExists(const char* name);
    bbool OpenDirectory(const char* name, Directory& directory);
    bbool ReadDirectory(Directory& directory, PackEntry& entry);
    bbool CloseDirectory(Directory& directory);
    bbool CreateDirectory(const char* name);
    bbool Open(const char* name, u32 mode, u32& file);
    bbool Read(void* data, u32 size, u32 position, u32 file, u32& done);
    bbool Write(const void* data, u32 size, u32 position, u32 file, u32& done);
    bbool Close(u32& file);
    bbool Delete(const char* name);
};

extern Pack* g_pack;

inline Pack* GetPack() { return g_pack; }

}  // namespace engine

#endif  // ENGINE_PACK_H

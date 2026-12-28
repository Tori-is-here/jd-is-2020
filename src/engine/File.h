#ifndef ENGINE_FILE_H
#define ENGINE_FILE_H

#include "Path.h"

namespace engine {

enum FileMode {
    FileMode_Write = 5
};

// A file on the disc, the SD card or in the console's memory
class File {
public:
    File();
    virtual ~File();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual void Unk10();
    virtual void Unk14();
    virtual void Unk18();
    virtual void Unk1C();
    virtual void Unk20();
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual void Unk2C();
    virtual void Unk30();
    virtual void Unk34();
    virtual void Unk38();

private:
    u32 m_unk4_0 : 1;
    u32 m_unk4_1 : 1;
    u32 m_unk4_2 : 30;
    void* m_unk8;
};

}  // namespace engine

#endif  // ENGINE_FILE_H

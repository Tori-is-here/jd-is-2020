#ifndef ENGINE_FILE_H
#define ENGINE_FILE_H

#include "Path.h"

namespace engine {

enum FileMode {
    FileMode_Create = 1 << 0,  // without what the file had
    FileMode_Read = 1 << 1,
    FileMode_Write = 1 << 2
};

enum SeekOrigin {
    SeekOrigin_Begin,
    SeekOrigin_Current,
    SeekOrigin_End
};

class BaseFile {
public:
    BaseFile() : m_unk4_0(0), m_unk4_1(0) {}
    virtual ~BaseFile() {}
    virtual bbool Open(const Path& path, u32 mode, u32 unk) = 0;
    virtual bbool Unk10() { return 0; }
    virtual u64 GetTime() = 0;
    virtual bbool Read(void* data, u32 size, u32* done) = 0;
    virtual bbool Read(void* data, u32 size) = 0;
    virtual bbool Write(const void* data, u32 size, u32* done) = 0;
    virtual bbool Write(const void* data, u32 size) = 0;
    virtual void Close() = 0;
    virtual u64 GetSize() = 0;
    virtual u64 GetStoredSize() { return GetSize(); }
    virtual u64 Seek(u64 offset, u16 origin) = 0;
    virtual bbool Unk38() { return 0; }

protected:
    u32 m_unk4_0 : 1;
    u32 m_unk4_1 : 1;
    u32 m_unk4_2 : 30;
};

// Passes everything on to the file that the path belongs to
class File : public BaseFile {
public:
    File();
    virtual ~File();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime();
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual bbool Unk38();

private:
    BaseFile* m_file;
};

typedef void (*FileCallback)(u32 unk1, u32 unk2);

void CallFileCallback(u32 unk2, u32 unk1);
FileCallback SetFileCallback(FileCallback callback);

bbool ReadFile(BaseFile& file, const Path& path, void*& data, u32& size, u32 unk, u32 heaps);
bbool WriteFile(BaseFile& file, const Path& path, const void* data, u32 size, u32 unk);

}  // namespace engine

#endif  // ENGINE_FILE_H

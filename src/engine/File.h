#ifndef ENGINE_FILE_H
#define ENGINE_FILE_H

#include "Path.h"

namespace engine {

enum FileMode {
    FileMode_Create = 1 << 0,  // without what the file had
    FileMode_Read = 1 << 1,
    FileMode_Write = 1 << 2,
    FileMode_Temporary = 1 << 3  // in "/tmp/"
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
    virtual void* GetHandle() { return NULL; }  // of the system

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
    virtual u64 GetTime() { return 0; }
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle();

private:
    BaseFile* m_file;
};

typedef bbool (*FileCallback)(u32 operation, bbool result);

// Lets the game change the result of a file operation
bbool CallFileCallback(bbool result, u32 operation);
FileCallback SetFileCallback(FileCallback callback);

bbool ReadFile(BaseFile& file, const Path& path, void*& data, u32& size, u32 unk, u32 heaps);
bbool WriteFile(BaseFile& file, const Path& path, const void* data, u32 size, u32 unk);

// What went wrong with a file on the internet. The names are guesses
struct FileError {
    enum Code {
        Code_None,
        Code_Unk1,
        Code_Unk2,
        Code_Unk3,
        Code_Unk4
    };

    s32 m_code;
    s32 m_detail;
};

// Files on the internet. These classes are not decompiled yet
class OnlineFile : public BaseFile {
public:
    bbool IsBusy();
    bbool HasFailed();
    u32 GetSpeed(f64 seconds);
    u32 GetLastSpeed(f64 seconds);
    const FileError& GetError();
};

class DownloadFile : public BaseFile {
public:
    u32 GetSpeed(f64 seconds);
    u32 GetLastSpeed(f64 seconds);
    const FileError& GetError();
    void Stop();
};

struct Url : public String8 {
    Url(const String8& x) : String8(x) {}
};

Url GetUrl(const Path& path);

// A file in a directory
struct FileEntry {
    Path m_path;
    u64 m_size;
    u64 m_time;
};

bbool MakeDirectory(const Path& path);  // unless there is something already
bbool RemoveDirectory(const Path& path);
bbool FileExists(const Path& path);
bbool DeleteFile(const Path& path);
const String8& GetHomeDirectory();
bbool HasRoom(u32 blocks, u32 files, u32* answer);
bbool ListFiles(const Path& path, Vector<FileEntry>& files, bbool unk);
bbool CreateDirectory(const Path& path);
bbool DeleteDirectory(const Path& path);
const char* GetSavePrefix();

}  // namespace engine

#endif  // ENGINE_FILE_H

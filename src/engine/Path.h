#ifndef ENGINE_PATH_H
#define ENGINE_PATH_H

#include "StringId.h"

#include <string.h>

namespace engine {

class Archive;

// The name of a file and the directory it is in. Paths share the names of the
// directories
class Path {
public:
    // A directory, and how many paths are using it
    struct Directory {
        Directory() : m_count(0) {}

        String8 m_name;
        s32 m_count;
    };

    enum Flag {
        Flag_Writable = 0x1,
        Flag_NameTooLong = 0x4,
        Flag_NoName = 0x8,
        Flag_NotAscii = 0x10,
        Flag_HasSpace = 0x20,
        Flag_Outside = 0x40,
        Flag_KeepSlashes = 0x80,
        Flag_KeepCase = 0x100
    };

    static const Path c_empty;

    static const char* GetTypeName() { return "Path"; }

    static const u32 c_maxLength = 256;
    static const u32 c_maxName = 65;

    Path() : m_directory(NULL), m_flags(0) {}
    Path(const char* path, u32 flags) : m_directory(NULL), m_flags(flags)
    {
        if (path && *path)
            Set(path, strlen(path), 1);
    }
    Path(const String8& path, u32 flags) : m_directory(NULL), m_flags(flags)
    {
        if (!path.IsEmpty())
            Set(path.CStr(), path.GetLength(), 1);
    }
    Path(const Path& x);
    ~Path() { Release(); }

    Path& operator=(const Path& x);
    void operator+=(const String8& x);
    void operator+=(const Path& x);

    void Serialize(Archive& archive);
    void SerializeDirectory(Archive& archive);
    String8 ToString() const;
    void ToString(String8& text) const;
    void CopyTo(char* to) const;
    void Set(const String8& path, u32 flags, bool normalize);
    u32 GetId();
    Path GetDirectory() const;
    void AddSlash();
    bbool StartsWith(const Path& x) const;
    u32 GetDepth() const;
    Path RemoveFirst(u32 count);
    String8 GetNameWithoutExtension() const;
    String8 GetExtension() const;
    void SetDirectory(const Path& x);
    void SetName(const String8& name);
    Path WithName(const String8& name) const;
    void SetExtension(const String8& extension);
    Path WithExtension(const String8& extension) const;

    String8& GetName() { return m_name; }
    const String8& GetName() const { return m_name; }
    u32 GetFlags() const { return m_flags; }
    bbool IsWritable() const { return m_flags & Flag_Writable; }
    void Reset()
    {
        Clear();
        m_flags = 0;
    }
    void SetReadOnly() { SetFlag(Flag_Writable, 0); }
    void SetWritable() { SetFlag(Flag_Writable, 1); }

    bbool operator==(const Path& x) const { return m_directory == x.m_directory && strcmp(m_name.CStr(), x.m_name.CStr()) == 0; }

    bbool IsEmpty() const { return m_directory == NULL && m_name.IsEmpty(); }
    bbool IsDefault() const { return IsEmpty() && m_flags == 0; }

private:
    void Set(const char* path, u32 length, bool normalize);
    void Release();
    void Clear()
    {
        Release();
        m_name.Clear();
    }
    void SetFlag(u32 flag, bbool on)
    {
        if (on)
            m_flags |= flag;
        else
            m_flags &= ~flag;
    }

    String8 m_name;
    Directory* m_directory;
    StringId m_id;
    u32 m_flags;
};

Path operator+(const Path& a, const String8& b);
Path operator+(const Path& a, const Path& b);
Path MakePath(const String8& directory, const String8& name, u32 flags);

// A path that only takes memory when there is one
class PathPointer {
public:
    PathPointer() : m_path(NULL) {}
    PathPointer(const PathPointer& x) : m_path(NULL) { Set(x.Get()); }
    ~PathPointer();

    void Set(const Path& path);
    const Path& Get() const { return m_path ? *m_path : Path::c_empty; }

private:
    Path* m_path;
};

}  // namespace engine

#endif  // ENGINE_PATH_H

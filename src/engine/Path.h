#ifndef ENGINE_PATH_H
#define ENGINE_PATH_H

#include "String8.h"

#include <string.h>

namespace engine {

// A number made from a text
class StringId {
public:
    StringId() : m_id(s_invalid) {}

    static const u32 s_invalid;

private:
    u32 m_id;
};

class Path {
public:
    Path() : m_file(NULL), m_flags(0) {}
    Path(const char* path, u32 flags) : m_file(NULL), m_flags(flags)
    {
        if (path && *path)
            Set(path, strlen(path), 1);
    }
    Path(const Path& x);
    ~Path() { Release(); }

private:
    void Set(const char* path, u32 length, bbool normalize);
    void Release();

    String8 m_directory;
    char* m_file;
    StringId m_id;
    u32 m_flags;
};

}  // namespace engine

#endif  // ENGINE_PATH_H

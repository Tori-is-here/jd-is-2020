// The game was made with a limit on how deep functions are inlined
#pragma inline_depth(6)

#include "Path.h"

#include "Archive.h"
#include "Map.h"
#include "Thread.h"

#include <string.h>

namespace engine {

u32 GetHash(const char* text);

// The names of all directories, by their hash
class DirectoryTable {
public:
    Path::Directory* Use(const char* name)
    {
        if (*name == '\0')
            return NULL;
        u32 hash = GetHash(name);
        m_lock.Lock();
        Path::Directory* directory = &Get(name, hash);
        ++directory->m_count;
        m_lock.Unlock();
        return directory;
    }

private:
    typedef Map<u32, Path::Directory> Bucket;

    Path::Directory& Get(const char* name, u32 hash)
    {
        Bucket& bucket = m_buckets[(hash + (hash >> 8)) & 0xFF];
        Bucket::Node* node = bucket.Find(hash);
        if (node != bucket.GetEnd())
            return node->m_value.m_second;
        Path::Directory& directory = bucket[hash];
        directory.m_name = name;
        directory.m_count = 0;
        return directory;
    }

    Bucket m_buckets[256];
    SpinLock m_lock;
};

static DirectoryTable s_directories;
static Path s_empty;

static void Join(char* to, const char* a, const char* b);

Path::Path(const Path& x) : m_directory(NULL), m_flags(x.m_flags)
{
    m_name = x.m_name;
    m_directory = x.m_directory;
    if (m_directory)
        ++m_directory->m_count;
    m_id = x.m_id;
}

Path& Path::operator=(const Path& x)
{
    if (this != &x)
    {
        Release();
        m_name = x.m_name;
        m_directory = x.m_directory;
        if (m_directory)
            ++m_directory->m_count;
        m_id = x.m_id;
        m_flags = x.m_flags;
    }
    return *this;
}

void Path::SerializeDirectory(Archive& archive)
{
    if (archive.IsReading())
    {
        Release();
        m_directory = NULL;
        u32 length = 0;
        char name[c_maxLength];
        archive.Serialize(length);
        archive.Serialize(name, length);
        name[length] = '\0';
        m_directory = s_directories.Use(name);
        m_id.Serialize(archive);
        archive.Serialize(m_flags);
    }
    else
    {
        const String8& name = m_directory ? m_directory->m_name : String8::c_empty;
        u32 length = name.GetLength();
        archive.Serialize(length);
        const u32 size = length;
        archive.Serialize(const_cast<char*>(name.CStr()), size);
        GetId();
        m_id.Serialize(archive);
        archive.Serialize(m_flags);
    }
}

void Path::Serialize(Archive& archive)
{
    m_name.Serialize(archive);
    SerializeDirectory(archive);
}

String8 Path::ToString() const
{
    char text[c_maxLength];
    CopyTo(text);
    return String8(text);
}

void Path::ToString(String8& text) const
{
    char buffer[c_maxLength];
    CopyTo(buffer);
    text = buffer;
}

void Path::CopyTo(char* to) const
{
    const char* directory = m_directory ? m_directory->m_name.CStr() : "";
    Join(to, directory, m_name.CStr());
}

void Path::Set(const String8& path, u32 flags, bool normalize)
{
    Clear();
    m_flags = flags;
    if (!path.IsEmpty())
        Set(path.CStr(), path.GetLength(), normalize);
}

u32 Path::GetId()
{
    if (!m_id.IsValid())
    {
        if (IsDefault())
            m_id.Clear();
        else
        {
            char text[c_maxLength];
            CopyTo(text);
            m_id = StringId(text);
        }
    }
    return m_id.GetValue();
}

Path Path::GetDirectory() const { return WithName(String8::c_empty); }

void Path::AddSlash()
{
    String8 text;
    ToString(text);
    text += "/";
    Set(text, m_flags, 1);
}

bbool Path::StartsWith(const Path& x) const
{
    String8 start;
    x.ToString(start);
    String8 text;
    ToString(text);
    text.Truncate(start.GetLength());
    return text == start;
}

u32 Path::GetDepth() const
{
    if (!m_directory)
        return 0;
    u32 length = m_directory->m_name.GetLength();
    u32 count = 0;
    for (u32 i = 0; i < length; ++i)
    {
        const char* text = m_directory->m_name.CStr();
        if (text[i] == '/')
            ++count;
    }
    return count;
}

Path Path::RemoveFirst(u32 count)
{
    String8 directory;
    if (m_directory)
        directory = m_directory->m_name.CStr();
    while (count && directory.GetLength())
    {
        const char* rest = directory.Find('/', 0, NULL);
        if (rest)
            ++rest;
        directory = rest;
        --count;
    }
    return Path(directory, m_flags);
}

String8 Path::GetNameWithoutExtension() const
{
    String8 name;
    const char* dot = strrchr(m_name.CStr(), '.');
    if (dot)
    {
        u32 length = dot - m_name.CStr();
        name.Set(m_name.CStr(), length);
    }
    else
        name.Set(m_name.CStr());
    return name;
}

String8 Path::GetExtension() const
{
    const char* dot = strrchr(m_name.CStr(), '.');
    if (dot)
        return String8(dot + 1);
    return String8(static_cast<const char*>(""));
}

void Path::SetDirectory(const Path& x)
{
    String8 name(m_name.CStr());
    String8 directory;
    x.ToString(directory);
    Set(directory + name, m_flags, 1);
}

void Path::SetName(const String8& name)
{
    m_name = name;
    if (!(m_flags & Flag_KeepCase))
        m_name.ToLower();
}

Path Path::WithName(const String8& name) const
{
    Path path(*this);
    path.SetName(name);
    return path;
}

void Path::SetExtension(const String8& extension)
{
    String8 lower(extension);
    lower.ToLower();
    const char* text = lower.CStr();
    bbool hasDot = 0;
    if (text && *text == '.')
        hasDot = 1;
    if (hasDot)
        ++text;
    m_name.Truncate(m_name.LastIndexOf('.', -1));
    if (text && *text)
    {
        if (m_name.GetLength() + strlen(text) + 1 < c_maxName)
        {
            m_name += ".";
            m_name += text;
        }
    }
    m_id.Clear();
}

Path Path::WithExtension(const String8& extension) const
{
    Path path(*this);
    path.SetExtension(extension);
    return path;
}

Path operator+(const Path& a, const String8& b)
{
    Path path(a);
    path += b;
    return path;
}

Path operator+(const Path& a, const Path& b)
{
    Path path(a);
    path += b;
    return path;
}

void Path::operator+=(const String8& x)
{
    String8 text;
    ToString(text);
    text += x;
    Set(text, m_flags, 1);
}

void Path::operator+=(const Path& x)
{
    String8 text;
    ToString(text);
    String8 other;
    x.ToString(other);
    text += other;
    Set(text, m_flags, 1);
}

Path MakePath(const String8& directory, const String8& name, u32 flags)
{
    if (directory.IsEmpty())
        return Path(name, flags);
    String8 text(directory);
    if (text[text.GetLength() - 1] != '/')
        text += '/';
    return Path(text + name, flags);
}

// Splits a path into directory and name. It makes the letters small, all
// slashes the same and takes out ".."
static void Split(const char* path, char* directory, char* name, u32 maxName, bbool* tooLong, bbool* outside, bbool keepSlashes,
                  bbool keepCase, bool normalize)
{
    char* to = directory;
    char* nameTo = name;
    char* nameEnd = name + maxName;
    char* slash = NULL;
    char c;
    char last = '\0';
    bbool noDirectory = 0;

    *tooLong = 0;
    do
    {
        c = *path++;
        if (normalize && c >= 'A' && c <= 'Z' && !keepCase)
            c += 'a' - 'A';
        else if (c == '\\')
            c = '/';
        if (c == '/')
        {
            if (last == '/' && !keepSlashes)
                continue;
            slash = to;
        }
        else if (c == '.' && last == '.')
        {
            if (to - directory <= 1)
            {
                *outside = 1;
                noDirectory = 1;
                break;
            }
            to -= 3;
            for (char* p = to; p != directory; --p)
            {
                if (*p == '/')
                {
                    to = p;
                    break;
                }
            }
            continue;
        }
        *to++ = c;
        last = c;
    } while (c != '\0');

    if (slash)
        path = slash + 1;
    else
    {
        noDirectory = 1;
        path = directory;
    }
    bbool started = 0;
    do
    {
        c = *path;
        if (!started && c != ' ' && c != '\0')
            started = 1;
        *nameTo++ = c;
        ++path;
        if (nameTo == nameEnd)
        {
            if (!started)
                *name = '\0';
            *tooLong = 1;
            nameEnd[-1] = '\0';
            if (slash)
                slash[1] = '\0';
            if (noDirectory)
                *directory = '\0';
            return;
        }
    } while (c != '\0' && (!started || c != ' '));

    if (!started)
        *name = '\0';
    else
        *nameTo = '\0';
    if (slash)
        slash[1] = '\0';
    if (noDirectory)
        *directory = '\0';
}

static void Join(char* to, const char* a, const char* b)
{
    while (true)
    {
        char c = *a;
        if (c == '\0')
            break;
        *to = c;
        ++a;
        ++to;
    }
    while (true)
    {
        char c = *b;
        *to = c;
        if (c == '\0')
            break;
        ++b;
        ++to;
    }
}

void Path::Set(const char* path, u32 length, bool normalize)
{
    bbool tooLong;
    if (length >= c_maxLength)
    {
        length = c_maxLength - 1;
        tooLong = 1;
    }
    else
        tooLong = 0;
    SetFlag(Flag_NameTooLong, tooLong);
    SetFlag(Flag_HasSpace, strchr(path, ' ') != NULL);
    SetFlag(Flag_NotAscii, !String8::IsAscii(path));

    char text[c_maxLength];
    char directory[c_maxLength];
    char name[c_maxName];
    CopyMemory(text, path, length + 1);
    text[length] = '\0';
    bbool nameTooLong = 0;
    bbool outside = 0;
    name[0] = '\0';
    Split(text, directory, name, c_maxName, &nameTooLong, &outside, (m_flags & Flag_KeepSlashes) != 0, (m_flags & Flag_KeepCase) != 0,
          normalize);
    m_directory = s_directories.Use(directory);
    m_name = name;
    SetFlag(Flag_NoName, nameTooLong);
    SetFlag(Flag_Outside, outside);
}

void Path::Release()
{
    if (m_directory)
        --m_directory->m_count;
    m_id.Clear();
    m_directory = NULL;
}

PathPointer::~PathPointer()
{
    delete m_path;
    m_path = NULL;
}

void PathPointer::Set(const Path& path)
{
    if (path.IsDefault())
    {
        delete m_path;
        m_path = NULL;
    }
    else if (!m_path)
        m_path = new (MemoryId(0x3A)) Path(path);
    else
        *m_path = path;
}

}  // namespace engine

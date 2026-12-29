#include "Engine.h"
#include "Path.h"

namespace engine {

String8 GetPlatformName(const u32& platform);

FileManager::FileManager() : m_unk4(0), m_platform(0xFFFFFFFF), m_unk48(NULL), m_unk4C(1) {}

void FileManager::SetPlatform(const u32& platform)
{
    m_cooked.Set(String8("CACHE/ITF_COOKED/") + GetPlatformName(platform), 0, true);
    m_cooked.AddSlash();
    m_platform = platform;
}

Path FileManager::Resolve(const Path& path, bbool unk)
{
    Path directory;
    if (GetCookedDirectory(directory, path))
        return directory.WithName(GetCookedName(path.GetName(), unk, m_platform, "ckd"));
    return path;
}

String8 FileManager::GetCookedName(const String8& name, bbool unk, const u32& platform, const String8& extension)
{
    String8 result;
    const char* nameText = name.CStr();
    const char* extensionText = extension.CStr();
    result.SetFormat("%s.%s", nameText, extensionText);
    return result;
}

Path FileManager::Resolve(const Path& path, const u32& platform, bbool unk)
{
    Path directory;
    if (GetCookedDirectory(directory, path, platform))
        return directory.WithName(GetCookedName(path.GetName(), unk, platform, "ckd"));
    return directory;
}

// Not in the program, but its strings are
Path FileManager::ResolveCache(const Path& path)
{
    String8 name = GetCookedName(path.GetName(), 0, m_platform, "cache");
    m_cache.Set(String8("CACHE/ITF_CACHE/"), 0, true);
    return m_cache.WithName(name);
}

bbool FileManager::GetCookedDirectory(Path& to, const Path& path)
{
    if (path.StartsWith(m_cooked))
        return 0;
    to = m_cooked + path.GetDirectory();
    return 1;
}

bbool FileManager::GetCookedDirectory(Path& to, const Path& path, const u32& platform)
{
    Path cooked(String8("CACHE/ITF_COOKED/") + GetPlatformName(platform), 0);
    cooked.AddSlash();
    if (path.StartsWith(cooked))
        return 0;
    to = cooked + path.GetDirectory();
    return 1;
}

void FileManager::SetRoot(const String8& root) { m_root.Set(root); }

Path FileManager::MakePath(const String8& path)
{
    Path result;
    String8 slashes(m_root);
    slashes.Replace('\\', '/');
    String8 backslashes(m_root);
    backslashes.Replace('/', '\\');
    u32 length = m_root.GetLength();
    if (!m_root.IsEmpty() && (slashes.Equals(path.SubString(0, length), 1) || backslashes.Equals(path.SubString(0, length), 1))) {
        result.Set(path.SubString(length, path.GetLength() - length), 0, true);
        result.SetReadOnly();
    } else {
        result.Set(path, Path::Flag_Writable | Path::Flag_KeepCase, true);
    }
    return result;
}

String8 FileManager::MakeName(const Path& path)
{
    Path full(path);
    if (!full.IsWritable() && !m_root.IsEmpty()) {
        String8 name;
        full.ToString(name);
        full = engine::MakePath(m_root, name, Path::Flag_KeepCase);
    }
    String8 result;
    full.ToString(result);
    result.Replace('\\', '/');
    return result;
}

FileManager::~FileManager() {}

}  // namespace engine

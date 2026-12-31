#include "AnimationFile.h"

#include "Archive.h"
#include "Engine.h"
#include "File.h"

namespace engine {

AnimationFile::AnimationFile() : m_version(0) {}

bbool AnimationFile::Read(const Path& path, bbool exists, bbool isNative)
{
    if (!exists && !GetFileServer()->Exists(path))
        return 0;
    BaseFile* file = GetFileServer()->Open(path, FileMode_Read);
    if (file)
    {
        if (!static_cast<u32>(file->GetSize()))
        {
            GetFileServer()->Close(file);
            return 0;
        }
        u32 size = file->GetSize();
        Archive archive(size, size, 1);
        if (!file->Read(archive.GetData(), size))
        {
            GetFileServer()->Close(file);
            return 0;
        }
        archive.StartReading();
        archive.CreatePointerTable();
        Serialize(archive, isNative);
        Unk10();
        // The file stays open
        return 1;
    }
    return 0;
}

bbool AnimationFile::Load(const Path& path, const u32& platform, bbool unk1, bbool unk2)
{
    Path cookedPath = GetFiles()->Resolve(path, platform, 1);
    if (!Read(cookedPath, 1, !(c_platformWii - platform)))
        return 0;
    OnLoaded(path, platform, unk1);
    return 1;
}

}  // namespace engine

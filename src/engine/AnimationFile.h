#ifndef ENGINE_ANIMATION_FILE_H
#define ENGINE_ANIMATION_FILE_H

#include "Path.h"

namespace engine {

class Archive;

const u32 c_platformWii = 5;

// The base of the 2D animation's data: skeletons, movements, banks and meshes.
// They are written to files as they are in the memory. The names are guesses
class AnimationFile {
public:
    AnimationFile();
    virtual ~AnimationFile() {}
    virtual void Serialize(Archive& archive, bbool isNative) = 0;
    virtual void Unk10() {}
    virtual void Clear() = 0;
    virtual bbool Unk18() { return 0; }
    virtual void OnLoaded(const Path& path, const u32& platform, bbool unk) {}

    // Reads the file that was made for this platform
    bbool Load(const Path& path, const u32& platform, bbool unk1, bbool unk2);

private:
    bbool Read(const Path& path, bbool exists, bbool isNative);

protected:
    u32 m_version;
};

}  // namespace engine

#endif  // ENGINE_ANIMATION_FILE_H

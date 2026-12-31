#ifndef ENGINE_SOUND_H
#define ENGINE_SOUND_H

#include "Resource.h"
#include "SoundFile.h"

namespace engine {

// The file of a short sound. The name is confirmed by the class's id
class Sound : public Resource {
public:
    Sound(const Path& path);
    virtual ~Sound() {}
    virtual u32 GetClassId() const { return 0x9B7EB41F; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0x9B7EB41F)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_Sound; }
    virtual bbool Load();
    virtual void UnloadData();

    SoundFile* GetFile() const { return m_soundFile; }

private:
    SoundFile* m_soundFile;
    u32 m_channelCount;
    bbool m_unk5C;
};

}  // namespace engine

#endif  // ENGINE_SOUND_H

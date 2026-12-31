#ifndef ENGINE_SOUND_RESOURCE_H
#define ENGINE_SOUND_RESOURCE_H

#include "Resource.h"
#include "SoundFile.h"

namespace engine {

// The file of a song's music, of which only the start is loaded. The name is a
// guess
class SoundResource : public Resource {
public:
    SoundResource(const Path& path);
    virtual ~SoundResource();
    virtual u32 GetType() { return ResourceType_MusicTrack; }
    virtual bbool Load();
    virtual void UnloadData();

    SoundFile* GetFile() const { return m_soundFile; }
    u32 GetSampleRate() const { return m_sampleRate; }
    u32 GetSampleCount() const { return m_sampleCount; }

private:
    SoundFile* m_soundFile;
    u32 m_sampleRate;
    u32 m_sampleCount;
};

}  // namespace engine

#endif  // ENGINE_SOUND_RESOURCE_H

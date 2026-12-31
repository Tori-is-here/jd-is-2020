#ifndef ENGINE_MUSIC_PART_RESOURCE_H
#define ENGINE_MUSIC_PART_RESOURCE_H

#include "Map.h"
#include "MusicTree.h"
#include "Resource.h"
#include "SoundFile.h"

namespace engine {

// The file of a part of the music. The name is a guess
class MusicPartResource : public Resource {
public:
    typedef Map<f32, StringId> Markers;

    MusicPartResource(const Path& path);
    virtual ~MusicPartResource();
    virtual u32 GetType() { return ResourceType_MusicPart; }
    virtual bbool Load();
    virtual void UnloadData();

    void SetPart(const MusicPart_Template& x)
    {
        m_part = x;
        m_hasPart = 1;
    }
    const StringId& GetName() const { return m_hasPart ? m_part.m_name : m_name; }
    u32 GetSampleCount() const { return m_sampleCount; }
    u32 GetSampleRate() const { return m_sampleRate; }
    Markers& GetMarkers() { return m_markers; }

private:
    SoundMemory* m_memory;
    SoundFile* m_soundFile;
    MusicPart_Template m_part;
    u32 m_sampleCount;
    u32 m_size;
    u32 m_blockSize;
    u32 m_sampleRate;
    bbool m_hasPart;
    bbool m_isBuffered;
    StringId m_name;    // if there is no part
    Markers m_markers;  // names of times in seconds
};

}  // namespace engine

#endif  // ENGINE_MUSIC_PART_RESOURCE_H

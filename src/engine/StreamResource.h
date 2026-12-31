#ifndef ENGINE_STREAM_RESOURCE_H
#define ENGINE_STREAM_RESOURCE_H

#include "Resource.h"
#include "SoundFile.h"

namespace engine {

// A sound that is read while it is played, of which at most the start is
// loaded. The name is a guess
class StreamResource : public Resource {
public:
    StreamResource(const Path& path);
    virtual ~StreamResource();
    virtual u32 GetType() { return ResourceType_SoundStream; }
    virtual bbool Load();
    virtual void UnloadData();

    SoundMemory* GetMemory() const { return m_memory; }
    SoundFile* GetFile() const { return m_soundFile; }
    u32 GetSampleCount() const { return m_sampleCount; }
    u32 GetSize() const { return m_size; }

private:
    SoundMemory* m_memory;
    SoundFile* m_soundFile;
    bbool m_isBuffered;
    u32 m_sampleCount;
    u32 m_size;
    u32 m_blockSize;
    u32 m_channelCount;
};

}  // namespace engine

#endif  // ENGINE_STREAM_RESOURCE_H

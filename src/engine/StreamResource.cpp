#include "StreamResource.h"
#include "WiiVoice.h"

namespace engine {

StreamResource::StreamResource(const Path& path)
    : Resource(path), m_memory(NULL), m_soundFile(NULL), m_isBuffered(0), m_sampleCount(0), m_size(0), m_blockSize(0), m_channelCount(0)
{
}

StreamResource::~StreamResource() { UnloadData(); }

bbool StreamResource::Load()
{
    const Path& path = GetFilePath();
    SoundFileReader reader;
    if (!reader.Open(path))
        return 0;
    m_soundFile = new (MemoryId_Sound) SoundFile(4);
    if (!m_soundFile->Open(reader))
        return 0;
    if (!(m_soundFile->GetFileHeader()->m_flags & 1))
        return 0;
    const WaveFormat* format = static_cast<const WaveFormat*>(m_soundFile->GetHeader("fmt "));
    m_channelCount = format->m_channelCount;
    if (format->m_type != 2)
        return 0;
    const char stereo[] = "datS";
    const char mono[] = "datL";
    const char* part = m_soundFile->GetHeaderSize(stereo) ? stereo : mono;
    m_size = m_soundFile->GetHeaderSize(part);
    // 14 samples are 8 bytes
    if (m_soundFile->GetHeaderSize(stereo))
    {
        m_blockSize = format->m_frameSize;
        m_sampleCount = m_size * 14 / 16;
    }
    else
    {
        m_blockSize = format->m_frameSize;
        m_sampleCount = m_size * 14 / 8;
    }
    m_soundFile->GetDataStart();
    if (m_isBuffered)
    {
        u64 bufferSize = SoundOutput::Get()->GetBufferSize(2, 2);
        u32 dataSize = m_soundFile->GetHeaderSize(part);
        u64 size = dataSize;
        if (size > bufferSize)
            size = bufferSize;
        // All of it, if the rest would be less than a buffer
        if (size < dataSize && dataSize - size < bufferSize)
            size = dataSize;
        m_memory = new (MemoryId_Sound) SoundMemory;
        m_memory->Allocate(size, 1, 3);
        if (!m_memory->GetData())
            return 0;
        reader.Seek(m_soundFile->GetDataStart(), 0);
        reader.Read(m_memory->GetData(), m_memory->GetSize());
    }
    return 1;
}

void StreamResource::UnloadData()
{
    if (m_soundFile)
        delete m_soundFile;
    m_soundFile = NULL;
    if (m_memory)
        delete m_memory;
    m_memory = NULL;
}

}  // namespace engine

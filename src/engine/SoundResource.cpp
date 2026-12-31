#include "SoundResource.h"

namespace engine {

SoundResource::SoundResource(const Path& path) : Resource(path), m_soundFile(NULL), m_sampleRate(0), m_sampleCount(0) {}

SoundResource::~SoundResource() { UnloadData(); }

bbool SoundResource::Load()
{
    SoundFileReader reader;
    if (!reader.Open(m_file))
        return 0;
    m_soundFile = new (MemoryId_Sound) SoundFile(4);
    if (!m_soundFile->Open(reader))
        return 0;
    u32 flags = m_soundFile->GetFileHeader()->m_flags;
    if (!(flags & 1) || !(flags & 2))
        return 0;
    const WaveFormat* format = static_cast<const WaveFormat*>(m_soundFile->GetHeader(c_formatPart));
    if (format->m_type != 2)
        return 0;
    // 14 samples are 8 bytes
    if (m_soundFile->GetHeaderSize(c_stereoDataPart))
        m_sampleCount = m_soundFile->GetDataSize() * 14 / 16;
    else
        m_sampleCount = m_soundFile->GetDataSize() * 14 / 8;
    m_sampleRate = format->m_sampleRate;
    return 1;
}

void SoundResource::UnloadData()
{
    if (m_soundFile)
        delete m_soundFile;
    m_soundFile = NULL;
}

}  // namespace engine

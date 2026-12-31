#include "MusicPartResource.h"
#include "WiiVoice.h"

namespace engine {

MusicPartResource::MusicPartResource(const Path& path)
    : Resource(path), m_memory(NULL), m_soundFile(NULL), m_sampleCount(0), m_size(0), m_blockSize(0), m_sampleRate(0), m_hasPart(0),
      m_isBuffered(0), m_name(StringId::c_invalid)
{
}

MusicPartResource::~MusicPartResource() { UnloadData(); }

bbool MusicPartResource::Load()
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
    m_soundFile->GetHeaderSize(c_stereoDataPart);
    m_size = m_soundFile->GetDataSize();
    // 14 samples are 8 bytes
    if (m_soundFile->GetHeaderSize(c_stereoDataPart))
    {
        m_blockSize = format->m_frameSize;
        m_sampleCount = m_size * 14 / 16;
    }
    else
    {
        m_blockSize = format->m_frameSize;
        m_sampleCount = m_size * 14 / 8;
    }
    m_sampleRate = format->m_sampleRate;
    if (m_isBuffered || (m_hasPart && m_part.m_unk24))
    {
        u64 bufferSize = SoundOutput::Get()->GetBufferSize(2, 2);
        u32 dataSize = m_soundFile->GetDataSize();
        u64 size = dataSize;
        if (size > bufferSize)
            size = bufferSize;
        // All of it, if the rest would be less than a buffer
        if (size < dataSize && dataSize - size < bufferSize)
            size = dataSize;
        m_memory = new (MemoryId_Sound) SoundMemory;
        m_memory->Allocate(size, 4, 3);
        if (!m_memory->GetData())
            return 0;
        reader.Seek(m_soundFile->GetDataStart(), 0);
        reader.Read(m_memory->GetData(), m_memory->GetSize());
    }
    m_markers.clear();
    f32 rate = m_sampleRate;
    if (m_soundFile->GetHeader(c_markerPart) && m_soundFile->GetHeader(c_textPart))
    {
        SoundMarkers markers(m_soundFile->GetHeader(c_markerPart), m_soundFile->GetHeaderSize(c_markerPart));
        SoundTexts texts(m_soundFile->GetHeader(c_textPart), m_soundFile->GetHeaderSize(c_textPart));
        for (u32 i = 0; i < markers.GetCount(); ++i)
        {
            StringId name(texts.Get(markers.GetTextId(i)));
            f32 time = markers.GetPosition(i) / rate;
            m_markers.InsertInPlace(Markers::Value(time, name));
        }
    }
    return 1;
}

void MusicPartResource::UnloadData()
{
    if (m_soundFile)
        delete m_soundFile;
    m_soundFile = NULL;
    if (m_memory)
        delete m_memory;
    m_memory = NULL;
}

}  // namespace engine

#include "MusicTrackStream.h"
#include "MusicTrackPlayers.h"
#include "SoundResource.h"
#include "WiiVoice.h"

namespace engine {

MusicTrackStream::MusicTrackStream(u32 channelCount)
    : SoundFileSource(channelCount), m_voice(NULL), m_sampleCount(0), m_startSample(0), m_file(NULL), m_rightHeader(NULL), m_leftHeader(NULL),
      m_start(0), m_position(0), m_memory(NULL), m_size(0), m_hasSought(0), m_isOpen(0)
{
    m_reader.Init(SoundOutput::Get()->GetBufferSize(2, channelCount));
}

MusicTrackStream::~MusicTrackStream() {}

void MusicTrackStream::Reset() { m_reader.Reset(); }

void MusicTrackStream::Open(SoundResource* resource, StreamVoice* voice, u64 start, const MusicTrackData* data)
{
    m_voice = voice;
    m_startSample = start;
    m_reader.Reset();
    m_fileReader.SetPath(resource->GetFilePath());
    u32 dataStart = resource->GetFile()->GetDataStart();
    m_size = resource->GetFile()->GetDataSize();
    m_file = resource->GetFile();
    m_sampleCount = m_file->GetSampleCount();
    m_leftHeader = m_file->GetHeader(c_leftDspPart);
    m_rightHeader = m_file->GetHeader(c_rightDspPart);
    m_start = GetSize(start);
    if (m_start >= m_size)
        m_start = m_size;
    m_partReader.Open(&m_fileReader, dataStart, m_size);
    m_reader.Open(NULL, 0, &m_partReader, NULL);
    m_reader.SetThread(GetSoundAdapter()->GetReadThread());
    MusicTrackStart* memory = GetSound()->m_trackPlayers->GetStarts().Find(data, dataStart + m_start);
    if (memory)
        m_memory = memory;
    m_position = 0;
    m_isOpen = 1;
    m_hasSought = 0;
}

void MusicTrackStream::Close()
{
    m_reader.Close();
    if (m_memory)
        GetSound()->m_trackPlayers->GetStarts().Remove(m_memory);
    m_memory = NULL;
    m_isOpen = 0;
}

void MusicTrackStream::Unk0C(bbool isPlaying)
{
    if (m_memory && !m_memory->IsLoaded())
    {
        m_reader.Update(0);
        return;
    }
    if (!m_hasSought)
    {
        u64 size = m_memory ? m_memory->GetSize() : 0;
        if (size + m_start > m_size)
            size = m_size - m_start;
        if (size + m_start != 0)
        {
            size += m_start;
            m_reader.Seek(size, 0);
        }
        m_hasSought = 1;
    }
    m_reader.Update(m_isOpen && isPlaying);
}

u64 MusicTrackStream::Read(void* to, u64 size)
{
    if (m_memory && m_position < m_memory->GetSize())
    {
        u32 count = size;
        if (m_position + count > m_memory->GetSize())
            count = u32(m_memory->GetSize()) - m_position;
        CopySound(to, reinterpret_cast<void*>(m_position + reinterpret_cast<u32>(m_memory->GetData())), 0, count);
        m_position += count;
        if (size == count)
            return count;
        return Read(reinterpret_cast<void*>(count + reinterpret_cast<u32>(to)), size - count) + count;
    }
    return m_reader.Read(to, size);
}

u64 MusicTrackStream::Unk14() 
{
    u64 size = m_reader.GetSize();
    return size - GetReadPosition();
}

u64 MusicTrackStream::GetSize(u64 frameCount) { return m_file ? u64(m_file->GetSize(u32(frameCount) * 2 / 3)) : 0; }

u64 MusicTrackStream::Unk18() { return m_reader.GetSize(); }

u64 MusicTrackStream::GetPosition()
{
    u32 position = GetReadPosition();
    return m_file ? u64(m_file->GetFrameCount(position)) : 0;
}

bbool MusicTrackStream::IsClosed() { return m_reader.IsClosed(); }

bbool MusicTrackStream::IsEmpty()
{
    bbool isEmpty = 0;
    if (m_isOpen && m_reader.IsEmpty())
        isEmpty = 1;
    return isEmpty;
}

bbool MusicTrackStream::Unk28()
{
    if (m_memory)
        return m_memory->IsLoaded() != 0;
    else
        return m_reader.HasData();
}

u64 MusicTrackStream::Unk1C() { return m_sampleCount; }

u64 MusicTrackStream::GetReadPosition()
{
    if (m_memory && m_position < m_memory->GetSize())
        return m_start + m_position;
    else
        return m_reader.GetPosition();
}

const void* MusicTrackStream::GetHeader(u32 channel)
{
    switch (channel)
    {
    case 0:
        return m_leftHeader;
    case 1:
        return m_rightHeader;
    }
    return NULL;
}

}  // namespace engine

#include "StreamSource.h"
#include "Engine.h"
#include "StreamInstance.h"
#include "WiiVoice.h"

namespace engine {

StreamSource::StreamSource(u32 channelCount)
    : SoundFileSource(channelCount), m_resource(NULL), m_unk128(0), m_loops(0), m_unk130(0), m_rightHeader(NULL), m_leftHeader(NULL)
{
    m_reader.Init(SoundOutput::Get()->GetBufferSize(2, channelCount));
}

StreamSource::~StreamSource() {}

void StreamSource::Open(StreamInstance* sound, StreamResource* resource)
{
    m_unk130 = 0;
    m_resource = resource;
    m_reader.Reset();
    m_loops = sound->m_unkA4;
    if (resource->GetFile())
    {
        m_fileReader.SetPath(resource->GetFilePath());
        u32 dataStart = resource->GetFile()->GetDataStart();
        u32 size = resource->GetFile()->GetDataSize();
        m_partReader.Open(&m_fileReader, dataStart, size);
        SoundMemory* memory = resource->GetMemory();
        if (memory)
            m_reader.Open(memory->GetData(), memory->GetSize(), &m_partReader, m_resource);
        else
            m_reader.Open(NULL, 0, &m_partReader, m_resource);
        m_rightHeader = resource->GetFile()->GetHeader(c_rightDspPart);
        m_leftHeader = resource->GetFile()->GetHeader(c_leftDspPart);
    }
    m_reader.SetThread(GetSoundAdapter()->GetReadThread());
    Unk34();
}

void StreamSource::Unk0C(bbool isPlaying) { m_reader.Update(isPlaying); }

u64 StreamSource::Unk1C() { return m_resource ? m_resource->GetSampleCount() : 0; }

u64 StreamSource::Read(void* to, u64 size) { return m_reader.Read(to, size); }

u64 StreamSource::Unk14()
{
    u64 size = m_reader.GetSize();
    return size - m_reader.GetPosition();
}

void StreamSource::Unk30()
{
    if (m_loops)
    {
        m_reader.Rewind();
        m_unk130 = 0;
    }
}

void StreamSource::Unk34()
{
    m_reader.Seek(0, 0);
    m_unk130 = 0;
}

u64 StreamSource::Unk18() { return m_resource ? m_resource->GetSize() : 0; }

u64 StreamSource::GetPosition()
{
    u64 position = m_reader.GetPosition();
    // 14 samples are 8 bytes
    if (m_rightHeader)
        return position * 14 / 16;
    else
        return position * 14 / 8;
}

bbool StreamSource::IsClosed() { return m_reader.IsClosed(); }

void StreamSource::Close()
{
    m_reader.Reset();
    m_resource = NULL;
}

void StreamSource::SetListener(SoundReadListener* x) { m_reader.SetListener(x); }

Resource* StreamSource::Unk24() { return m_resource; }

const void* StreamSource::GetHeader(u32 channel)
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

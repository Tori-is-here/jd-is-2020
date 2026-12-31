#include "VideoSound.h"
#include "SoundPlayer.h"

#include "Engine.h"

namespace engine {

static const f32 c_sampleRate = 32000.0f;

static StringId s_player = "video";

VideoSound::VideoSound()
    : SoundStream(c_channelCount),
      m_player(NULL),
      m_frames(NULL),
      m_capacity(0),
      m_readIndex(0),
      m_count(0),
      m_isStarted(false),
      m_isReady(false),
      m_writeIndex(0),
      m_step(1.0f),
      m_time(0.0f),
      m_isFirst(true)
{
    for (u32 i = 0; i < c_channelCount; ++i)
        m_last[i] = 0.0f;
}

VideoSound::~VideoSound() { Close(); }

void VideoSound::Open(u32 sampleRate, StringId type)
{
    m_step = f32(sampleRate) / c_sampleRate;
    Allocate(c_capacity);
    m_player = GetSound()->m_players->Find(s_player);
    if (m_player)
        m_player->Open(this, type);
}

void VideoSound::Close()
{
    if (m_player)
    {
        m_player->Stop();
        m_player->Close();
        m_player = NULL;
    }
    Free();
}

void VideoSound::Start()
{
    if (m_player)
        m_player->Start();
}

void VideoSound::Stop()
{
    if (m_player)
        m_player->Stop();
}

void VideoSound::Pause()
{
    if (m_player)
        m_player->Pause();
}

void VideoSound::Resume()
{
    if (m_player)
        m_player->Resume();
}

void VideoSound::AddSamples(Vector<s32>& counts)
{
    Vector<s32>::Iterator end = counts.end();
    for (Vector<s32>::Iterator i = counts.begin(); i != end; ++i)
        m_count += *i;
    OnAdded(1);
}

s32 VideoSound::Write(f32** samples, s32 count)
{
    f32* from[c_channelCount];
    from[0] = samples[0];
    from[1] = samples[1];
    f32 next[c_channelCount];
    u32 used = 0;
    bbool hasNext = 0;
    s32 written = 0;
    while (used < count)
    {
        s16* to = m_frames[m_writeIndex].m_samples;
        if (m_isFirst)
        {
            for (u32 i = 0; i < m_channelCount; ++i)
            {
                next[i] = *from[i]++;
                *to++ = GetSample(next[i]);
            }
            m_isFirst = false;
            ++used;
            hasNext = 1;
        }
        else
        {
            if (!hasNext)
            {
                for (u32 i = 0; i < m_channelCount; ++i)
                    next[i] = *from[i]++;
                hasNext = 1;
                ++used;
            }
            for (u32 i = 0; i < m_channelCount; ++i)
                *to++ = GetSample((1.0f - m_time) * m_last[i] + m_time * next[i]);
        }
        m_time += m_step;
        while (m_time > 1.0f)
        {
            for (u32 i = 0; i < m_channelCount; ++i)
            {
                m_last[i] = next[i];
                next[i] = *from[i]++;
            }
            ++used;
            m_time -= 1.0f;
        }
        ++written;
        m_writeIndex = (m_writeIndex + 1) % m_capacity;
    }
    return written;
}

u64 VideoSound::Read(SoundBuffer& buffer)
{
    if (!m_isStarted)
    {
        // Waits until there is enough for the next time too
        m_isReady = m_count > u32(buffer.m_frameCount);
        if (m_count < buffer.m_frameCount * 2)
            return 0;
        m_isStarted = true;
    }
    else if (m_count < buffer.m_frameCount)
        return 0;

    u32 count = buffer.m_frameCount;
    u32 size;
    u32 rest = 0;
    if (m_readIndex + count > m_capacity)
    {
        rest = (m_readIndex + count) % m_capacity;
        count = m_capacity - m_readIndex;
    }
    size = count * sizeof(Frame);
    CopySound(buffer.m_data, m_frames + m_readIndex, 0, size);
    if (rest)
        CopySound(reinterpret_cast<void*>(size + reinterpret_cast<u32>(buffer.m_data)), m_frames, 0, rest * sizeof(Frame));
    m_readIndex = (m_readIndex + buffer.m_frameCount) % m_capacity;
    m_count -= buffer.m_frameCount;
    return buffer.m_frameCount * (m_channelCount * sizeof(s16));
}

void VideoSound::OnAdded(bbool unk) {}

void VideoSound::Allocate(u32 capacity)
{
    m_frames = reinterpret_cast<Frame*>(new (MemoryId_VideoSound) s16[capacity * c_channelCount]);
    m_capacity = capacity;
    m_readIndex = 0;
    m_writeIndex = 0;
}

void VideoSound::Free()
{
    delete[] m_frames;
    m_frames = NULL;
    m_capacity = 0;
    m_readIndex = 0;
    m_writeIndex = 0;
}

}  // namespace engine

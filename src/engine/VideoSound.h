#ifndef ENGINE_VIDEO_SOUND_H
#define ENGINE_VIDEO_SOUND_H

#include "SoundStream.h"
#include "Vector.h"

namespace engine {

class SoundPlayer;

// Plays the sound of a video. The names are guesses
class VideoSound : public SoundStream {
public:
    VideoSound();
    virtual ~VideoSound();
    virtual u64 Read(SoundBuffer& buffer);

    void Open(u32 sampleRate, StringId type);
    void Close();
    void Start();
    void Stop();
    void Pause();
    void Resume();
    // Lets the player read them
    void AddSamples(Vector<s32>& counts);
    // How many frames there are of them, at the sample rate of the player
    s32 Write(f32** samples, s32 count);

    bool IsReady() const { return m_isReady; }
    s32 GetUsed() const { return m_capacity - m_count; }

private:
    static const u32 c_channelCount = 2;
    static const u32 c_capacity = 128000;
    static const s32 c_maxSample = 32767;

    // Two samples of 16 bits
    struct Frame {
        s16 m_samples[c_channelCount];
    };

    void Allocate(u32 capacity);
    void Free();
    void OnAdded(bbool unk);
    static s16 GetSample(f32 x)
    {
        s32 sample = s32(x * 32767.0f);
        if (sample > c_maxSample)
            sample = c_maxSample;
        if (sample < -c_maxSample)
            sample = -c_maxSample;
        return sample;
    }

    SoundPlayer* m_player;
    Frame* m_frames;  // a ring
    u32 m_capacity;
    u32 m_readIndex;
    u32 m_count;
    bool m_isStarted;
    bool m_isReady;
    u32 m_writeIndex;
    f32 m_step;  // of the time between two samples of the video
    f32 m_time;
    f32 m_last[c_channelCount];
    bool m_isFirst;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_SOUND_H

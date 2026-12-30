#ifndef ENGINE_VIDEO_PLAYER_H
#define ENGINE_VIDEO_PLAYER_H

#include "ObjectFactory.h"
#include "Path.h"
#include "../videodecoder/DecoderHandle.h"

namespace engine {

class Texture;

// The names in this file are guesses

// What a video follows. It can be paused
class VideoClock {
public:
    VideoClock();

    virtual ~VideoClock() {}
    virtual f64 GetTime() const;
    virtual void Start();
    virtual void Stop();
    virtual void Pause();
    virtual void Resume();
    virtual void Reset(const f32& unk);
    virtual void Update(const f32& unk) {}
    virtual bbool IsPaused() const { return 0.0 != m_pauseTime; }

private:
    f64 m_startTime;
    f64 m_pauseTime;
    f64 m_stopTime;
    f64 m_pausedDuration;
};

// A name that depends on something
class VideoName : public String8 {
public:
    VideoName() {}
    VideoName(const String8& x) : String8(x) {}
};

// Which video to play, and how
class VideoInfo : public FactoryObject {
public:
    static const u32 c_id = 0x3A8EB0B1;

    VideoInfo();
    virtual ~VideoInfo() {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

    Path m_path;
    VideoName m_audio;
    void* m_file;  // if it is loaded already
    String8 m_channel;
    u32 m_unk38;
    u32 m_unk3C;
    u32 m_unk40;
    u32 m_loops;
    u32 m_unk48;
    u32 m_unk4C;
    StringId m_type;
};

// The part that shows the pictures and plays the sound
class VideoConsumer {
public:
    void PauseSound();
    void ResumeSound();
};

class VideoPlayer {
public:
    VideoPlayer();
    virtual ~VideoPlayer();

    void Init(VideoClock* clock, const VideoInfo& info);
    void Open(f64 start, f64 end);
    bbool IsReady() const;
    void Play();
    void Stop();
    void Close();
    bbool IsClosed() const;
    void Update(f64 time);
    bbool IsAtEnd() const;
    bbool IsStarving() const;
    VideoConsumer* GetConsumer() const;

private:
    VideoInfo m_info;
    videodecoder::DecoderHandle m_clip;
    VideoConsumer* m_consumer;
    VideoClock* m_clock;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_PLAYER_H

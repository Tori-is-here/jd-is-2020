#ifndef ENGINE_VIDEO_PLAYER_H
#define ENGINE_VIDEO_PLAYER_H

#include "ObjectFactory.h"
#include "Path.h"
#include "VideoName.h"
#include "../videodecoder/DecoderHandle.h"
#include "../videodecoder/InStream.h"
#include "../videodecoder/Params.h"

namespace videodecoder {
class MPD;
}

namespace engine {

class Texture;
class VideoConsumer;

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
    bbool IsRunning() const { return 0.0 == m_stopTime && 0.0 == m_pauseTime; }

private:
    f64 m_startTime;
    f64 m_pauseTime;
    f64 m_stopTime;
    f64 m_pausedDuration;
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
    VideoName m_url;  // instead of the path
    videodecoder::MPD* m_file;  // for a video that has several versions
    String8 m_channel;
    bbool m_loadsFirst;
    bbool m_hasAlpha;
    s32 m_audio;
    bbool m_loops;
    bbool m_downloads;
    u32 m_bufferSize;
    StringId m_soundType;
};

class VideoPlayer {
public:
    VideoPlayer();
    virtual ~VideoPlayer();

    void Init(VideoClock* clock, const VideoInfo& info);
    void Open(f64 start, f64 duration);
    bbool IsReady();
    void Play();
    void Stop();
    void Close();
    bbool IsClosed() const;
    void Seek(f64 time);
    bbool IsSeekDone() const;
    void Update(f64 time);
    bbool IsAtEnd() const;
    bbool IsStarving();
    VideoConsumer* GetConsumer() const;
    bbool HasError();
    videodecoder::DecoderError GetError();

private:
    bbool IsOpen();
    bbool IsRemoved() const;
    void ResetClip() { m_clip = videodecoder::DecoderHandle::Invalid(); }

    VideoInfo m_info;
    videodecoder::DecoderHandle m_clip;
    VideoConsumer* m_consumer;
    VideoClock* m_clock;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_PLAYER_H

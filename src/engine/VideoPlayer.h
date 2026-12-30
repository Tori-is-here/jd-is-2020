#ifndef ENGINE_VIDEO_PLAYER_H
#define ENGINE_VIDEO_PLAYER_H

#include "Beat.h"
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

// What a video follows
class VideoClock {
public:
    virtual ~VideoClock() {}
    virtual f64 GetTime() const = 0;
    virtual void Start() {}
    virtual void Stop() {}
    virtual void Pause() {}
    virtual void Resume() {}
    virtual void Reset(Beat beat) = 0;
    virtual void Update(Beat beat) = 0;
    virtual bbool IsPaused() const { return 0; }
};

// Follows the time of the game. It can be paused
class GameVideoClock : public VideoClock {
public:
    GameVideoClock();

    virtual ~GameVideoClock() {}
    virtual f64 GetTime() const;
    virtual void Start();
    virtual void Stop();
    virtual void Pause();
    virtual void Resume();
    virtual void Reset(Beat beat);
    virtual void Update(Beat beat) {}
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

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void* Create() const { return new (MemoryId_Serializer) VideoInfo; }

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
    const VideoInfo& GetInfo() const { return m_info; }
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

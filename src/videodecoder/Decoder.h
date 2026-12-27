#ifndef VIDEODECODER_DECODER_H
#define VIDEODECODER_DECODER_H

#include "Frame.h"
#include "Params.h"

#include <stddef.h>

namespace videodecoder {

class Clock;
class Consumer;
class InStream;

enum DecoderState {
    DecoderState_Closed,
    DecoderState_Paused,
    DecoderState_Playing,
    DecoderState_Failed
};

struct VideoInfo {
    int m_width;
    int m_height;
    int m_frameCount;
    double m_framesPerSecond;
    double m_sampleRate;
    int m_channels;
    int m_unk24;
    const char* m_title;
};

class Decoder {
public:
    Decoder(Clock* clock, InStream* stream, const VideoClipInfo& info);
    virtual ~Decoder() {}
    virtual void Open() = 0;
    virtual void Seek(double time) = 0;
    virtual void Resume() = 0;
    virtual void Pause() = 0;
    virtual void Shutdown() = 0;
    virtual void SetEndTime(double time) = 0;
    virtual void SetConsumer(Consumer* consumer) = 0;
    virtual void RemoveConsumer() = 0;
    virtual void Query(int what, const void* arg) = 0;
    virtual bool CanDecode() = 0;
    virtual void Decode() = 0;
    virtual void Update() = 0;
    virtual bool IsStarving() = 0;
    // How many seconds before its start a video is opened
    virtual double GetPreloadTime() = 0;
    virtual double Unk44() = 0;

    Clock* GetClock() const { return m_clock; }
    int GetState() const { return m_state; }
    bool IsOpen() const { return m_state != DecoderState_Closed; }
    int GetError() const { return m_error; }

protected:
    int GetCurrentDisplayFrame();
    int TimeToFrame(double time);
    void Fail(int error);

    Clock* m_clock;
    InStream* m_stream;
    double m_startTime;
    double m_duration;
    int m_clipFrames;
    int m_state;
    VideoInfo m_videoInfo;
    int m_currentFrame;
    int m_error;
    bool m_looping;
    unsigned int m_loopCount;
};

}  // namespace videodecoder

#endif

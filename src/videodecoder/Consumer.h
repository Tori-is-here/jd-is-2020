#ifndef VIDEODECODER_CONSUMER_H
#define VIDEODECODER_CONSUMER_H

#include "Frame.h"

#include <stddef.h>

namespace videodecoder {

class ClientProfiler;
class Clock;
class ConsumerImpl;
class Decoder;

extern const ImageFormat g_noImageFormat;
extern const AudioFormat g_noAudioFormat;

// The part of the game that shows a video. The functions that call it are in the
// game's own code.
class Consumer {
public:
    Consumer();
    virtual ~Consumer();
    virtual bool IsBoundTo(Decoder* decoder) = 0;
    virtual bool Unk10() = 0;
    virtual bool WantsAudio() = 0;
    virtual void CopyImage(const VideoFrame& source, VideoFrame& target) = 0;
    virtual int CopyAudio(const AudioFrame& source, AudioFrame& target) = 0;

    VideoFrame PopFreeVideo();
    bool IsFreeVideoEmpty();
    void PushVideo(const VideoFrame& frame);
    bool IsVideoFull();
    AudioFrame PopFreeAudio();
    bool IsFreeAudioEmpty();
    void PushAudio(const AudioFrame& frame);
    bool IsAudioFull();

    bool BindConsumer(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat, Decoder* decoder,
                      Clock* clock, const PlaybackRange& range);
    bool UnbindConsumer();
    bool Seek(int position);
    bool Query(int what, const void* arg);
    ClientProfiler* GetProfiler() const;

private:
    ConsumerImpl* m_impl;
};

}  // namespace videodecoder

#endif

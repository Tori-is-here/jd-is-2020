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

// The part of the game that shows a video: the decoder puts pictures and sound
// into its queues, and the game takes them out
class Consumer {
public:
    Consumer();
    virtual ~Consumer();
    virtual bool IsBoundTo(Decoder* decoder) = 0;
    virtual bool Unk10() = 0;
    virtual bool WantsAudio() = 0;
    virtual void CopyImage(const VideoFrame& source, VideoFrame& target) = 0;
    virtual int CopyAudio(const AudioFrame& source, AudioFrame& target) = 0;

    // For the decoder and the game
    VideoFrame PopFreeVideo();
    bool IsFreeVideoEmpty();
    void PushVideo(const VideoFrame& frame);
    bool IsVideoFull();
    void PushFreeVideo(const VideoFrame& frame);
    bool IsFreeVideoFull();
    VideoFrame PopVideo();
    bool IsVideoEmpty();
    AudioFrame PopFreeAudio();
    bool IsFreeAudioEmpty();
    void PushAudio(const AudioFrame& frame);
    bool IsAudioFull();
    void PushFreeAudio(const AudioFrame& frame);
    bool IsFreeAudioFull();
    AudioFrame PopAudio();
    bool IsAudioEmpty();

    // For the decoder: these are carried out in ProcessCommands()
    bool BindConsumer(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat, Decoder* decoder,
                      Clock* clock, const PlaybackRange& range);
    bool UnbindConsumer();
    bool Seek(int position);
    bool Query(int what, const void* arg);

    // For the game
    void ProcessCommands();
    ClientProfiler* SetProfiler(ClientProfiler* profiler);
    ClientProfiler* GetProfiler() const;

protected:
    virtual void OnBind(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat, Decoder* decoder,
                        Clock* clock, const PlaybackRange& range) = 0;
    virtual void OnUnbind() = 0;
    virtual void OnSeek(int position) = 0;
    virtual void OnQuery(int what, const void* arg) = 0;

private:
    ConsumerImpl* m_impl;
};

}  // namespace videodecoder

#endif

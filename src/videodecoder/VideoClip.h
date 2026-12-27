#ifndef VIDEODECODER_VIDEOCLIP_H
#define VIDEODECODER_VIDEOCLIP_H

#include "Decoder.h"
#include "InStream.h"
#include "Params.h"
#include "VideoClipStreamingControl.h"

namespace videodecoder {

class Clock;
class Consumer;
class Factory;

// A video that the game plays, with the clock, the data and the decoder it uses
class VideoClip {
public:
    VideoClip(const VideoClipParams& params, const DecoderConfig& config, Factory* factory);
    ~VideoClip();

    DecoderHandle GetHandle();
    bool IsOpen();
    void GetError(DecoderError& error);
    void Update(CommandList& commands);
    void Cancel();

    Decoder* GetDecoder() { return m_decoder; }
    const DecoderConfig& GetConfig() const { return m_config; }
    void SetConsumer(Consumer* consumer) { m_consumer = consumer; }
    bool IsStarving() const { return m_streaming.IsPaused(); }

private:
    Clock* m_clock;
    InStream* m_stream;
    DecoderConfig m_config;
    Decoder* m_decoder;
    Consumer* m_consumer;
    unsigned int m_id;
    VideoClipInfo m_info;
    double m_lastTime;
    VideoClipStreamingControl m_streaming;
};

}  // namespace videodecoder

#endif

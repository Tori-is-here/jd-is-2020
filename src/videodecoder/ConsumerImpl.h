#ifndef VIDEODECODER_CONSUMERIMPL_H
#define VIDEODECODER_CONSUMERIMPL_H

#include "Consumer.h"
#include "LLQueue.h"

namespace videodecoder {

struct ConsumerBinding {
    ConsumerBinding(const ImageFormat& imageFormat = g_noImageFormat, int unk30 = 10,
                    const AudioFormat& audioFormat = g_noAudioFormat, Decoder* decoder = NULL, Clock* clock = NULL,
                    const PlaybackRange& range = PlaybackRange())
        : m_imageFormat(imageFormat), m_unk30(unk30), m_audioFormat(audioFormat), m_decoder(decoder), m_clock(clock), m_range(range)
    {
    }

    ImageFormat m_imageFormat;
    int m_unk30;
    AudioFormat m_audioFormat;
    Decoder* m_decoder;
    Clock* m_clock;
    PlaybackRange m_range;
};

struct ConsumerQuery {
    ConsumerQuery(int what = 0, const void* arg = NULL) : m_what(what), m_arg(arg) {}

    int m_what;
    const void* m_arg;
};

struct ConsumerSeek {
    ConsumerSeek(int position = 0) : m_position(position) {}

    int m_position;
};

enum ConsumerCommandType {
    ConsumerCommand_Bind,
    ConsumerCommand_Unbind,
    ConsumerCommand_Seek,
    ConsumerCommand_Query,
    ConsumerCommand_None
};

// A request from the game to the thread that decodes
struct ConsumerCommand {
    explicit ConsumerCommand(ConsumerCommandType type = ConsumerCommand_None) : m_type(type) {}
    ConsumerCommand(ConsumerCommandType type, const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat,
                    Decoder* decoder, Clock* clock, const PlaybackRange& range)
        : m_type(type), m_binding(imageFormat, unk30, audioFormat, decoder, clock, range)
    {
    }
    ConsumerCommand(ConsumerCommandType type, int seek) : m_type(type), m_seek(seek) {}
    ConsumerCommand(ConsumerCommandType type, int what, const void* arg) : m_type(type), m_query(what, arg)
    {
    }

    ConsumerCommandType m_type;
    ConsumerBinding m_binding;
    ConsumerQuery m_query;
    ConsumerSeek m_seek;
};

// The queues between the thread that decodes and the game, which shows the result
class ConsumerImpl {
public:
    ConsumerImpl();

    bool BindConsumer(const ImageFormat& imageFormat, int unk30, const AudioFormat& audioFormat, Decoder* decoder, Clock* clock,
                      const PlaybackRange& range);
    bool UnbindConsumer();
    bool Seek(int position);
    bool Query(int what, const void* arg);

    ClientProfiler* SetProfiler(ClientProfiler* profiler);
    ClientProfiler* GetProfiler() const;

    VideoFrame PopFreeVideo() { return m_freeVideo.pop(); }
    bool IsFreeVideoEmpty() { return m_freeVideo.IsEmpty(); }
    void PushFreeVideo(const VideoFrame& frame) { m_freeVideo.push(frame); }
    bool IsFreeVideoFull() { return m_freeVideo.IsFull(); }

    VideoFrame PopVideo() { return m_video.pop(); }
    bool IsVideoEmpty() { return m_video.IsEmpty(); }
    void PushVideo(const VideoFrame& frame) { m_video.push(frame); }
    bool IsVideoFull() { return m_video.IsFull(); }

    AudioFrame PopFreeAudio() { return m_freeAudio.pop(); }
    bool IsFreeAudioEmpty() { return m_freeAudio.IsEmpty(); }
    void PushFreeAudio(const AudioFrame& frame) { m_freeAudio.push(frame); }
    bool IsFreeAudioFull() { return m_freeAudio.IsFull(); }

    AudioFrame PopAudio() { return m_audio.pop(); }
    bool IsAudioEmpty() { return m_audio.IsEmpty(); }
    void PushAudio(const AudioFrame& frame) { m_audio.push(frame); }
    bool IsAudioFull() { return m_audio.IsFull(); }

    ConsumerCommand PopCommand() { return m_cmdQueue.pop(); }
    bool IsCommandQueueEmpty() { return m_cmdQueue.IsEmpty(); }

private:
    LLQueue<VideoFrame, 64> m_freeVideo;
    LLQueue<VideoFrame, 64> m_video;
    LLQueue<AudioFrame, 64> m_freeAudio;
    LLQueue<AudioFrame, 64> m_audio;
    LLQueue<ConsumerCommand, 8> m_cmdQueue;
    ClientProfiler* m_profiler;
};

}  // namespace videodecoder

#endif

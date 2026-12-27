#ifndef VIDEODECODER_VIDEOCLIPSTREAMINGCONTROL_H
#define VIDEODECODER_VIDEOCLIPSTREAMINGCONTROL_H

#include "DecoderCommand.h"

namespace videodecoder {

class Clock;
class Decoder;
class InStream;

// Pauses a video while its data arrives too slowly
class VideoClipStreamingControl {
public:
    VideoClipStreamingControl(const DecoderHandle& handle, Clock* clock, InStream* stream, Decoder* decoder);

    void Update(CommandList& commands);
    bool IsPaused() const { return m_state == State_Paused; }

private:
    enum State {
        State_Playing,
        State_Paused,
        State_Done
    };

    DecoderHandle m_handle;
    Clock* m_clock;
    InStream* m_stream;
    Decoder* m_decoder;
    int m_state;
};

}  // namespace videodecoder

#endif

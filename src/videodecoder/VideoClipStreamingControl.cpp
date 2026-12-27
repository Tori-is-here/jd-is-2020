#include "VideoClipStreamingControl.h"
#include "Clock.h"
#include "Decoder.h"
#include "InStream.h"
#include "Log.h"

namespace videodecoder {

VideoClipStreamingControl::VideoClipStreamingControl(const DecoderHandle& handle, Clock* clock, InStream* stream, Decoder* decoder)
    : m_handle(handle), m_clock(clock), m_stream(stream), m_decoder(decoder), m_state(State_Playing)
{
}










void VideoClipStreamingControl::Update(CommandList& commands)
{
    if (m_state != State_Done && m_stream->IsOpen())
    {
        if (m_state == State_Playing && !m_stream->Unk38())
            m_state = State_Done;
        else if (m_state == State_Playing && m_decoder->IsStarving())
        {
            double time = m_clock->GetTime();
            DecoderCommand command(DecoderCommand_Pause, m_handle, time);
            commands.push_back(command);
            m_state = State_Paused;
            DECODER_INFO(LogLevel_Low, "Video clip (%s) will be paused because of starving input data (streaming)", m_stream->GetName());
        }
        else if (m_state == State_Paused && !m_decoder->IsStarving())
        {
            double time = m_clock->GetTime();
            DecoderCommand command(DecoderCommand_Resume, m_handle, time);
            commands.push_back(command);
            m_state = State_Playing;
            DECODER_INFO(LogLevel_Low, "Video clip (%s) resumed from pause caused by starving input data (streaming)", m_stream->GetName());
        }
    }
}

}  // namespace videodecoder

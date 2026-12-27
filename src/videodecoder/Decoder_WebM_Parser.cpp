#include "Decoder_WebM_Parser.h"
#include "Decoder_WebM_StreamAdaptive.h"
#include "Decoder_WebM_StreamClassic.h"
#include "InStream.h"
#include "Log.h"
#include "Memory.h"

#include <string.h>

namespace videodecoder {

void WebMInfo::Clear()
{
    memset(this, 0, sizeof(*this));
}

Decoder_WebM_Parser::Decoder_WebM_Parser() : m_stream(NULL)
{
    for (int i = 0; i < 2; ++i)
        m_tracks[i].Clear();
    m_state.Clear();
    m_info.Clear();
}












bool Decoder_WebM_Parser::Init(InStream* stream, const DecoderConfig* config)
{
    if (stream->IsAdaptive())
        m_stream = new (Alloc(sizeof(Decoder_WebM_StreamAdaptive), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) Decoder_WebM_StreamAdaptive;
    else
        m_stream = new (Alloc(sizeof(Decoder_WebM_StreamClassic), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) Decoder_WebM_StreamClassic;
    bool result = m_stream && m_stream->Init(stream, config);
    return result && InitInfos();
}



void Decoder_WebM_Parser::Shutdown()
{
    m_info.Clear();
    if (m_stream)
    {
        m_stream->Shutdown();
        Delete(m_stream, __FILE__, __LINE__);
        m_stream = NULL;
    }
}

bool Decoder_WebM_Parser::InitVideo(Decoder* decoder)
{
    if (!m_tracks[TrackType_Video].IsPresent())
    {
        DECODER_LOG(LogLevel_High, "Video contains no video track.");
        return false;
    }

    if (m_tracks[TrackType_Video].HasConsumer())
    {
        DECODER_LOG(LogLevel_Low, "Consumer already registered for track %d", TrackType_Video);
        return false;
    }
    m_tracks[TrackType_Video].m_consumer = decoder;
    return true;
}

void Decoder_WebM_Parser::ShutdownVideo()
{
    m_tracks[TrackType_Video].m_consumer = NULL;
}


// A video without sound is fine
bool Decoder_WebM_Parser::InitAudio(Decoder* decoder)
{
    if (m_tracks[TrackType_Audio].IsPresent())
    {
        if (m_tracks[TrackType_Audio].HasConsumer())
        {
            DECODER_LOG(LogLevel_Low, "Consumer already registered for track %d", TrackType_Audio);
            return false;
        }
        m_tracks[TrackType_Audio].m_consumer = decoder;
    }
    return true;
}

void Decoder_WebM_Parser::ShutdownAudio()
{
    m_tracks[TrackType_Audio].m_consumer = NULL;
}

bool Decoder_WebM_Parser::HasAudio()
{
    return m_tracks[TrackType_Audio].IsPresent();
}

const unsigned char* Decoder_WebM_Parser::GetAudioHeader(size_t& size)
{
    if (m_tracks[TrackType_Audio].IsPresent())
        return m_stream->GetSegment()->GetTracks()->GetTrackByNumber(m_tracks[TrackType_Audio].m_number)->GetCodecPrivate(size);
    return NULL;
}







bool Decoder_WebM_Parser::AdvanceToNextFrame()
{
    m_state.m_endOfStream = false;
    m_state.m_track = DoParse(false);
    if (m_state.m_track != TrackType_None)
    {
        DECODER_ASSERT(m_tracks[m_state.m_track].IsPresent(), "DoParse() returned a track type which is not present in the video!");
        DECODER_ASSERT(m_tracks[m_state.m_track].HasConsumer(), "DoParse() returned a track type which does not have a consumer!");
        DECODER_ASSERT(m_tracks[m_state.m_track].m_frame, "DoParse() returned a track type which does not have a webm frame associated!");
        m_state.m_time = m_tracks[m_state.m_track].m_time;
    }
    return !m_state.m_endOfStream;
}

bool Decoder_WebM_Parser::AcquireFrame(int track, int index, const unsigned char** data, unsigned int* size)
{
    if (m_tracks[track].IsPresent() && m_tracks[track].HasConsumer() && m_tracks[track].m_frame && !m_state.m_endOfStream)
    {
        *data = NULL;
        long length = 0;
        if (m_tracks[track].m_frame->Map(m_stream->GetReader(), *data, length) == 0 && *data)
        {
            *size = length;
            m_tracks[track].m_index = index;
            m_tracks[track].m_data = *data;
            return true;
        }
    }
    *data = NULL;
    *size = 0;
    return false;
}





void Decoder_WebM_Parser::DiscardFrame(int track, int index)
{
    if (index == m_tracks[track].m_index)
    {
        m_tracks[track].m_frame->Unmap(m_stream->GetReader(), m_tracks[track].m_data);
        m_tracks[track].m_frame = NULL;
        m_tracks[track].m_index = -1;
        m_tracks[track].m_data = NULL;
    }
    else
        DECODER_LOG(LogLevel_Low, "Mismatch between aquired frame (%d) and the frame being discarded (%d)", m_tracks[track].m_index, index);
}


bool Decoder_WebM_Parser::SeekRequest(int frame, int* found, bool unk)
{
    DECODER_ASSERT(CanSeek(), "Requesting seeking but the seek is not allowed!");




    int frameCount = m_info.m_duration * m_info.m_framesPerSecond;
    if (frame >= frameCount)
    {
        DECODER_LOG(LogLevel_Medium, "Seeking past the end of the video (frame %d, max video frame %d) on %s.", frame, frameCount, m_stream->GetName());
        return false;
    }

    for (int i = 0; i < 2; ++i)
    {
        if (m_tracks[i].m_index != -1)
        {
            DECODER_LOG(LogLevel_Low, "Can't seek while frames are being acquired (track %d).", i);
            return false;
        }
    }

    if (!DoSeek(frame, found, unk))
        return false;
    return true;
}





bool Decoder_WebM_Parser::InitInfos()
{
    DECODER_ASSERT(m_stream->GetSegment(), "Calling InitInfos() on a non-initialized parser state!");



    const mkvparser::Segment* segment = m_stream->GetSegment();
    if (!segment->GetInfo())
    {
        DECODER_LOG(LogLevel_Low, "WebM parse error: Can't generate caches without segment information. Possible failure in segment header parsing.");
        return false;
    }
    double scale = segment->GetInfo()->GetTimeCodeScale();
    m_info.m_duration = segment->GetDuration() / scale / 1000.0;
    m_info.m_title = segment->GetInfo()->GetTitleAsUTF8();


    const mkvparser::Tracks* tracks = segment->GetTracks();
    if (!tracks)
    {
        DECODER_LOG(LogLevel_Low, "WebM parse error: Can't generate caches without track information. Possible failure in segment header parsing.");
        return false;
    }
    unsigned long count = tracks->GetTracksCount();
    for (unsigned long i = 0; i < count; ++i)
    {
        const mkvparser::Track* track = tracks->GetTrackByIndex(i);

        if (!track)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Error generating track cache: null track found. Possible failure in segment header parsing.");
            return false;
        }
        switch (track->GetType())
        {
        case 1:
        {
            const mkvparser::VideoTrack* video = static_cast<const mkvparser::VideoTrack*>(track);
            m_tracks[TrackType_Video].m_number = video->GetNumber();
            m_info.m_framesPerSecond = video->GetFrameRate();
            m_info.m_width = video->GetWidth();
            m_info.m_height = video->GetHeight();
            if (m_info.m_framesPerSecond <= 0.0)
                m_info.m_framesPerSecond = 25.0;
            break;
        }
        case 2:
        {
            const mkvparser::AudioTrack* audio = static_cast<const mkvparser::AudioTrack*>(track);
            m_tracks[TrackType_Audio].m_number = audio->GetNumber();
            m_info.m_channels = audio->GetChannels();
            m_info.m_sampleRate = audio->GetSamplingRate();
            break;
        }
        }
    }
    return true;
}

// Looks for the next frame that a consumer wants, and returns its track
int Decoder_WebM_Parser::DoParse(bool restart)
{
    bool found = false;
    int result = TrackType_None;
    while (!found)
    {
        if (restart)
            m_state.m_frameInBlock = 0;
        else
        {
            ++m_state.m_frameInBlock;
            if (!m_stream->GetCurrentBlock() || m_stream->GetCurrentBlock()->GetBlock()->GetFrameCount() <= m_state.m_frameInBlock)
            {
                m_state.m_endOfStream = !m_stream->AdvanceToNextBlock();
                if (!m_state.m_endOfStream)
                    m_state.m_frameInBlock = 0;
            }
        }

















        if (m_stream->GetCurrentBlock() && !m_state.m_endOfStream)
        {
            const mkvparser::Block* block = m_stream->GetCurrentBlock()->GetBlock();
            if (block)
            {
                for (int i = 0; i < 2; ++i)
                {
                    if (block->GetTrackNumber() == m_tracks[i].m_number && m_tracks[i].IsPresent() && m_tracks[i].HasConsumer())
                    {
                        result = i;
                        found = true;
                        break;
                    }
                }
            }
            else
            {
                DECODER_LOG(LogLevel_Low, "In Decoder_WebM_Parser::DoParse(), error getting Block from Block entry!");
                m_state.m_endOfStream = true;
                break;
            }
        }
        else
        {
            m_state.m_endOfStream = true;
            break;
        }
    }
    if (found)
        ParseCurrentBlock(result);
    return found ? result : TrackType_None;
}



void Decoder_WebM_Parser::ParseCurrentBlock(int track)
{
    DECODER_ASSERT(m_stream->GetCurrentBlock(), "Calling Decoder_WebM_Parser::ParseCurrentBlock() with no current block set!");
    DECODER_ASSERT(m_stream->GetCurrentBlock()->GetBlock(), "In Decoder_WebM_Parser::ParseCurrentBlock(); current block (entry) does not have a block!");
    DECODER_ASSERT(track != TrackType_None, "In Decoder_WebM_Parser::ParseCurrentBlock(); current block track type is unknown!");
    DECODER_ASSERT(m_stream->GetCurrentBlock()->GetBlock()->GetTrackNumber() == m_tracks[track].m_number, "In Decoder_WebM_Parser::ParseCurrentBlock(); current block (entry) track number does not match the input parameter!");
    DECODER_ASSERT(m_tracks[track].IsPresent(), "In Decoder_WebM_Parser::ParseCurrentBlock(); input parameter's track is not present in the video!");
    DECODER_ASSERT(m_tracks[track].HasConsumer(), "In Decoder_WebM_Parser::ParseCurrentBlock(); input parameter's track does not have consumer!");

    const mkvparser::Block* block = m_stream->GetCurrentBlock()->GetBlock();
    DECODER_ASSERT(m_state.m_frameInBlock < block->GetFrameCount(), "In Decoder_WebM_Parser::ParseCurrentBlock(); m_state.m_frameInBlock is invalid!");
    m_tracks[track].m_frame = &block->GetFrame(m_state.m_frameInBlock);
    m_tracks[track].m_time = block->GetTime(m_stream->GetCurrentBlock()->GetCluster()) / 1000000000.0;
}




bool Decoder_WebM_Parser::DoSeek(int frame, int* found, bool unk)
{
    DECODER_ASSERT(m_stream->GetCues(), "Cannot seek because segment has no cues!");
    m_state.m_endOfStream = false;
    switch (m_stream->DoSeek(frame, unk, m_tracks[TrackType_Video].m_number, found))
    {
    case Decoder_WebM_Stream::SeekResult_Ok:
        m_state.m_track = DoParse(true);
        if (m_state.m_track != TrackType_None)
            m_state.m_time = m_tracks[m_state.m_track].m_time;
        else
            m_state.m_endOfStream = true;
        break;
    case Decoder_WebM_Stream::SeekResult_Failed:
        return false;
    case Decoder_WebM_Stream::SeekResult_EndOfStream:
        m_state.m_endOfStream = true;
        break;
    }
    return !m_state.m_endOfStream;
}

}  // namespace videodecoder

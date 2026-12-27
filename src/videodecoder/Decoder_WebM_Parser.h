#ifndef VIDEODECODER_DECODER_WEBM_PARSER_H
#define VIDEODECODER_DECODER_WEBM_PARSER_H

#include "Params.h"
#include "mkvparser.hpp"

#include <stddef.h>

namespace videodecoder {

class Decoder;
class InStream;

enum TrackType {
    TrackType_None = -1,
    TrackType_Video,
    TrackType_Audio
};

struct WebMInfo {
    void Clear();

    float m_duration;
    const char* m_title;
    double m_framesPerSecond;
    int m_width;
    int m_height;
    double m_sampleRate;
    int m_channels;
};

// Reads the file, or the files if the video has several versions
class Decoder_WebM_Stream {
public:
    enum SeekResult {
        SeekResult_Ok,
        SeekResult_Failed,
        SeekResult_EndOfStream
    };

    virtual ~Decoder_WebM_Stream() {}
    virtual bool Init(InStream* stream, const DecoderConfig* config) = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual bool AdvanceToNextBlock() = 0;
    virtual SeekResult DoSeek(int frame, bool unk, int track, int* found) = 0;
    virtual mkvparser::Segment* GetSegment() = 0;
    virtual const mkvparser::Segment* GetSegment() const = 0;
    virtual const mkvparser::Cues* GetCues() = 0;
    virtual const mkvparser::BlockEntry* GetCurrentBlock() = 0;
    virtual void Resume() = 0;
    virtual void Pause() = 0;
    virtual bool CanSeek() = 0;
    virtual int GetBufferedPercent() = 0;
    virtual const char* GetName() = 0;
    virtual bool IsStarving() = 0;
    virtual bool IsEndOfStream() = 0;
    virtual mkvparser::IMkvReader* GetReader() = 0;
    virtual const mkvparser::IMkvReader* GetReader() const = 0;
};

class Decoder_WebM_Parser {
public:
    Decoder_WebM_Parser();

    bool Init(InStream* stream, const DecoderConfig* config);
    void Shutdown();
    bool InitVideo(Decoder* decoder);
    void ShutdownVideo();
    bool InitAudio(Decoder* decoder);
    void ShutdownAudio();
    bool HasAudio();
    const unsigned char* GetAudioHeader(size_t& size);
    // Goes to the next picture or packet of sound. Returns false at the end.
    bool AdvanceToNextFrame();
    bool AcquireFrame(int track, int index, const unsigned char** data, unsigned int* size);
    void DiscardFrame(int track, int index);
    bool SeekRequest(int frame, int* found, bool unk);

    void Update()
    {
        if (m_stream)
            m_stream->Update();
    }
    void Resume() { m_stream->Resume(); }
    void Pause() { m_stream->Pause(); }
    bool CanSeek() { return m_stream->CanSeek(); }
    int GetBufferedPercent() { return m_stream->GetBufferedPercent(); }
    bool IsStarving() { return m_stream->IsStarving(); }
    bool IsEndOfStream() { return m_stream->IsEndOfStream(); }

    double GetTime() const { return m_state.m_time; }
    int GetTrack() const { return m_state.m_track; }
    const WebMInfo& GetInfo() const { return m_info; }

private:
    bool InitInfos();
    int DoParse(bool restart);
    void ParseCurrentBlock(int track);
    bool DoSeek(int frame, int* found, bool unk);

    struct Track {
        void Clear()
        {
            m_frame = NULL;
            m_consumer = NULL;
            m_number = -1;
            m_index = -1;
            m_data = NULL;
            m_time = 0.0;
        }

        bool IsPresent() const { return m_number != -1; }
        bool HasConsumer() const { return m_consumer != NULL; }

        const mkvparser::Block::Frame* m_frame;
        Decoder* m_consumer;
        int m_number;
        int m_index;
        const unsigned char* m_data;
        double m_time;
    };

    struct State {
        void Clear()
        {
            m_frameInBlock = 0;
            m_track = TrackType_None;
            m_endOfStream = false;
        }

        int m_frameInBlock;
        double m_time;
        int m_track;
        int m_unk14;
        volatile bool m_endOfStream;
    };

    Decoder_WebM_Stream* m_stream;
    Track m_tracks[2];
    State m_state;
    WebMInfo m_info;
};

}  // namespace videodecoder

#endif

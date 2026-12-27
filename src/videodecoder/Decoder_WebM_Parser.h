#ifndef VIDEODECODER_DECODER_WEBM_PARSER_H
#define VIDEODECODER_DECODER_WEBM_PARSER_H

#include "mkvparser.hpp"

#include <stddef.h>

namespace videodecoder {

class Decoder;
class InStream;

struct DecoderConfig {
    int m_unk0;
    int m_unk4;
    int m_unk8;
    unsigned int m_threads;
    unsigned int m_cores[8];
};

enum TrackType {
    TrackType_None = -1,
    TrackType_Video,
    TrackType_Audio
};

struct WebMInfo {
    WebMInfo() { Clear(); }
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
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Resume() = 0;
    virtual void Pause() = 0;
    virtual bool CanSeek() = 0;
    virtual int Unk3C() = 0;
    virtual void Unk40() = 0;
    virtual void Unk44() = 0;
    virtual bool Unk48() = 0;
};

class Decoder_WebM_Parser {
public:
    Decoder_WebM_Parser();

    bool Init(InStream* stream, const DecoderConfig* config);
    void Shutdown();
    bool RegisterVideo(Decoder* decoder);
    void UnregisterVideo();
    bool RegisterAudio(Decoder* decoder);
    void UnregisterAudio();
    bool HasAudio();
    const unsigned char* GetAudioHeader(unsigned int& size);
    bool Parse();
    bool AcquireFrame(int track, int index, unsigned char** data, unsigned int* size);
    void ReleaseFrame(int track, int index);
    bool Seek(int frame, int* found, bool unk);

    void Update()
    {
        if (m_stream)
            m_stream->Update();
    }
    void Resume() { m_stream->Resume(); }
    void Pause() { m_stream->Pause(); }
    bool CanSeek() { return m_stream->CanSeek(); }
    int Unk3C() { return m_stream->Unk3C(); }
    void Unk44() { m_stream->Unk44(); }
    bool Unk48() { return m_stream->Unk48(); }

    double GetTime() const { return m_state.m_time; }
    int GetTrack() const { return m_state.m_track; }
    const WebMInfo& GetInfo() const { return m_info; }

private:
    struct Track {
        Track() : m_frame(NULL), m_consumer(NULL), m_number(-1), m_index(-1), m_data(NULL), m_time(0.0) {}

        const mkvparser::Block::Frame* m_frame;
        Decoder* m_consumer;
        int m_number;
        int m_index;
        const unsigned char* m_data;
        double m_time;
    };

    struct State {
        State() : m_unk0(0), m_track(TrackType_None), m_unk18(false) {}

        int m_unk0;
        double m_time;
        int m_track;
        int m_unk14;
        bool m_unk18;
    };

    Decoder_WebM_Stream* m_stream;
    Track m_tracks[2];
    State m_state;
    WebMInfo m_info;
};

}  // namespace videodecoder

#endif

#ifndef VIDEODECODER_PARAMS_H
#define VIDEODECODER_PARAMS_H

#include "Frame.h"

#include <string.h>

namespace videodecoder {

class Clock;
class InStreamCreator;

struct CodecConfig {
    int m_unk0;
    unsigned char m_unk4[8];
};

// How to load a video
struct LoadBufferingConfig {
    unsigned int m_bufferCount;
    unsigned int m_bufferSize;
    int m_unkC;
};

// The threads which decode and load a video
struct ThreadingConfig {
    int m_priority;
    unsigned int m_processor;
    int m_unk8;
    unsigned int m_threads;
    unsigned int m_cores[7];
    unsigned int m_loadProcessor;
};

// How to run a video's decoder
struct DecoderConfig {
    void SetDefaults()
    {
        memset(this, 0, sizeof(*this));
        m_threading.m_priority = 3;
    }

    ThreadingConfig m_threading;
    LoadBufferingConfig m_loadBuffering;
};

struct FacadeParams {
    void SetDefaults()
    {
        memset(this, 0, sizeof(*this));
        m_decoder.m_threading.m_priority = 3;
    }

    CodecConfig m_codec;
    DecoderConfig m_decoder;
};

enum VideoClipFlags {
    VideoClipFlag_StartLater = 1 << 0,  // open the video shortly before it starts
    VideoClipFlag_CloseAtEnd = 1 << 1,
    VideoClipFlag_Loop = 1 << 2
};

enum VideoClipType {
    VideoClipType_WebM
};

struct VideoClipInfo {
    double m_startTime;
    double m_duration;
    int m_unk10;
    unsigned int m_flags;
    int m_type;
    int m_unk1C;
};

class ClockCreator {
public:
    virtual ~ClockCreator() {}
    virtual Clock* Create() = 0;
};

struct VideoClipParams {
    VideoClipInfo m_info;
    InStreamCreator* m_streamCreator;
    ClockCreator* m_clockCreator;
};

}  // namespace videodecoder

#endif

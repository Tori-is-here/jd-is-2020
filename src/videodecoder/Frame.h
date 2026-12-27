#ifndef VIDEODECODER_FRAME_H
#define VIDEODECODER_FRAME_H

namespace videodecoder {

struct ImagePlane {
    int m_stride;
    int m_width;
    int m_height;
};

// The size of each part of a picture
struct ImageFormat {
    ImagePlane m_planes[4];
};

struct AudioFormat {
    int m_present;
    unsigned int m_channels;
    unsigned int m_sampleRate;
};

bool operator!=(const ImageFormat& a, const ImageFormat& b);
bool operator!=(const AudioFormat& a, const AudioFormat& b);

struct VideoFrame {
    void Clear();

    ImageFormat m_format;
    unsigned char* m_data[4];
    double m_time;
    int m_index;
    int m_unk4C;
};

struct AudioFrame {
    void Clear();

    double m_time;
    float** m_samples;
    int m_sampleCount;
    int m_sampleOffset;
    int m_unk14;
};

// The part of a video to play, in seconds
struct PlaybackRange {
    PlaybackRange() { Set(0.0, 0.0, 0.0, false); }

    void Set(double start, double duration, double framesPerSecond, bool looping)
    {
        m_start = start;
        m_duration = duration;
        m_framesPerSecond = framesPerSecond;
        m_looping = looping;
    }

    double m_start;
    double m_duration;
    double m_framesPerSecond;
    bool m_looping;
};

}  // namespace videodecoder

#endif

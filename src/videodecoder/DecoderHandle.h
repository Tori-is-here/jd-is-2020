#ifndef VIDEODECODER_DECODERHANDLE_H
#define VIDEODECODER_DECODERHANDLE_H

#include <stddef.h>

namespace videodecoder {

class VideoClip;

struct DecoderHandle {
    static DecoderHandle Invalid()
    {
        DecoderHandle handle;
        handle.m_clip = NULL;
        handle.m_id = 0;
        return handle;
    }

    VideoClip* m_clip;
    unsigned int m_id;
};

inline VideoClip* GetVideoClip(DecoderHandle handle) { return handle.m_clip; }

inline bool operator==(DecoderHandle a, DecoderHandle b) { return a.m_clip == b.m_clip && a.m_id == b.m_id; }

}  // namespace videodecoder

#endif

#ifndef ENGINE_VIDEO_STREAM_CREATOR_H
#define ENGINE_VIDEO_STREAM_CREATOR_H

#include "Path.h"
#include "VideoName.h"
#include "../videodecoder/InStreamCreator_MPD.h"

namespace engine {

// Opens the stream of a file, or of an address on the internet if there is one
class VideoStreamCreator : public videodecoder::InStreamCreator {
public:
    VideoStreamCreator(const Path& path, const VideoName& url, bbool loadsFirst, bbool downloads);
    virtual ~VideoStreamCreator() {}
    virtual videodecoder::InStream* Create();

private:
    Path m_path;
    VideoName m_url;
    bbool m_loadsFirst;
    bbool m_isWritable;
    bbool m_downloads;
};

// The same for a video that has several versions
class AdaptiveVideoStreamCreator : public videodecoder::InStreamCreator_MPD {
public:
    AdaptiveVideoStreamCreator(videodecoder::MPD* mpd, bbool loadsFirst, bbool downloads);
    virtual ~AdaptiveVideoStreamCreator() {}
    virtual videodecoder::InStream* CreateInStream(const char* url);

private:
    bbool m_loadsFirst;
    bbool m_downloads;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_STREAM_CREATOR_H

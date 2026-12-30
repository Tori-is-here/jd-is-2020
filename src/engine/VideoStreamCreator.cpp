#include "VideoStreamCreator.h"

#include "CacheVideoStream.h"
#include "DownloadVideoStream.h"
#include "FileVideoStream.h"
#include "LoadedVideoStream.h"
#include "OnlineVideoStream.h"
#include "ResourceVideoStream.h"

#include <string.h>

namespace engine {

using videodecoder::InStream;

static inline bbool IsOnline(const char* url)
{
    return url && strstr(url, "http") == url;
}

VideoStreamCreator::VideoStreamCreator(const Path& path, const VideoName& url, bbool loadsFirst, bbool downloads)
    : m_path(path), m_url(url), m_loadsFirst(loadsFirst), m_isWritable(path.IsWritable() != 0), m_downloads(downloads)
{
}

InStream* VideoStreamCreator::Create()
{
    if (!m_url.IsEmpty())
    {
        if (m_loadsFirst)
            return new (MemoryId_Video) ResourceVideoStream(m_url);
        if (m_downloads)
            return new (MemoryId_Video) DownloadVideoStream(m_url);
        return new (MemoryId_Video) OnlineVideoStream(m_url);
    }
    if (m_isWritable)
        return new (MemoryId_Video) CacheVideoStream(m_path);
    if (m_loadsFirst)
        return new (MemoryId_Video) LoadedVideoStream(m_path);
    return new (MemoryId_Video) FileVideoStream(m_path);
}

AdaptiveVideoStreamCreator::AdaptiveVideoStreamCreator(videodecoder::MPD* mpd, bbool loadsFirst, bbool downloads)
    : videodecoder::InStreamCreator_MPD(mpd), m_loadsFirst(loadsFirst), m_downloads(downloads)
{
}

InStream* AdaptiveVideoStreamCreator::CreateInStream(const char* url)
{
    if (IsOnline(url))
    {
        VideoStreamCreator creator(Path(), url, m_loadsFirst, m_downloads);
        return creator.Create();
    }
    VideoStreamCreator creator(Path(url, 0), VideoName(), m_loadsFirst, m_downloads);
    return creator.Create();
}

}  // namespace engine

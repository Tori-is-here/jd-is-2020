#include "VideoProfiler.h"

#include "EngineTypes.h"

namespace engine {

VideoProfiler::VideoProfiler()
{
    Reset();
}

__declspec(weak) void VideoProfiler::Reset() {}

__declspec(weak) videodecoder::ClientProfiler* VideoProfiler::GetClient()
{
    return NULL;
}

}  // namespace engine

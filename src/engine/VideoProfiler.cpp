#include "VideoProfiler.h"

#include "EngineTypes.h"

namespace engine {

VideoProfiler::VideoProfiler()
{
    Reset();
}

__declspec(weak) void VideoProfiler::Reset() {}

__declspec(weak) void VideoProfiler::Init() {}

__declspec(weak) void VideoProfiler::OnClose() {}

__declspec(weak) void VideoProfiler::OnBind() {}

__declspec(weak) void VideoProfiler::SetName(const String8&) {}

__declspec(weak) void VideoProfiler::SetPictures(bbool, u32) {}

__declspec(weak) void VideoProfiler::Update() {}

__declspec(weak) videodecoder::ClientProfiler* VideoProfiler::GetClient()
{
    return NULL;
}

}  // namespace engine

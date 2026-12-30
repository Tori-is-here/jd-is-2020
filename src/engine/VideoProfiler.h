#ifndef ENGINE_VIDEO_PROFILER_H
#define ENGINE_VIDEO_PROFILER_H

#include "String8.h"
#include "../videodecoder/ClientProfiler.h"

namespace engine {

// Would measure how long the parts of the video decoder take, but does nothing
// in the released game. The names are guesses
class VideoProfiler {
public:
    VideoProfiler();

    void Reset();
    void Init();
    void OnClose();
    void OnBind();
    void SetName(const String8& name);
    void SetPictures(bbool isComplete, u32 count);
    void Update();
    videodecoder::ClientProfiler* GetClient();
};

}  // namespace engine

#endif  // ENGINE_VIDEO_PROFILER_H

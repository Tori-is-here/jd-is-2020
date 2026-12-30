#ifndef ENGINE_VIDEO_NAME_H
#define ENGINE_VIDEO_NAME_H

#include "String8.h"

namespace engine {

// The address of a video on the internet
class VideoName : public String8 {
public:
    VideoName() {}
    VideoName(const char* x) : String8(x) {}
    VideoName(const String8& x) : String8(x) {}
};

}  // namespace engine

#endif  // ENGINE_VIDEO_NAME_H

#ifndef ENGINE_WII_VIDEO_CONSUMER_H
#define ENGINE_WII_VIDEO_CONSUMER_H

#include "VideoConsumer.h"

namespace engine {

// The part that shows the pictures of a video, on the Wii. The names are
// guesses
class WiiVideoConsumer : public VideoConsumer {
public:
    WiiVideoConsumer(const VideoConsumerSettings& settings);
    virtual ~WiiVideoConsumer();
    virtual void CopyImage(const videodecoder::VideoFrame& source, videodecoder::VideoFrame& target);
    virtual void Update();
    virtual void Draw();

protected:
    virtual void CreateTexture(s32 width, s32 height);
    virtual void DestroyTexture();
    virtual void* BeginDraw();
    virtual void EndDraw(void* previous);

private:
    static const u32 c_wantedPictures = 5;
    static const u32 c_maxPictures = 8;
};

}  // namespace engine

#endif  // ENGINE_WII_VIDEO_CONSUMER_H

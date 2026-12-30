#ifndef ENGINE_VIDEO_CHANNELS_H
#define ENGINE_VIDEO_CHANNELS_H

#include "EngineTypes.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class VideoChannel;
class VideoConsumer;
class VideoTextures;

// The channels, each of which can show one video at a time. The names are
// guesses
class VideoChannels {
public:
    VideoChannels(VideoTextures* textures);
    ~VideoChannels();

    void Add(StringId channel, VideoConsumer* x);
    void Remove(StringId channel, VideoConsumer* x);
    void Show(StringId channel, VideoConsumer* x);
    void Hide(StringId channel, VideoConsumer* x);
    void Draw();
    void Update(f32 time);

private:
    Vector<VideoChannel*> m_channels;
    VideoTextures* m_textures;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_CHANNELS_H

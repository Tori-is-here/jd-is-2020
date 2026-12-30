#ifndef ENGINE_VIDEO_MANAGER_H
#define ENGINE_VIDEO_MANAGER_H

#include "Singleton.h"
#include "StringId.h"
#include "Vector.h"
#include "VideoChannels.h"
#include "VideoSystem.h"
#include "VideoTextures.h"

namespace videodecoder {
class Facade;
}

namespace engine {

class PleoComponent;
class PleoTextureGraphicComponent;

// Looks after the videos of the game: the decoder, the components that play
// videos, and those that show them. Most names are guesses
class VideoManager : public Singleton<VideoManager> {
public:
    VideoManager();
    virtual ~VideoManager();

    // Makes the manager and the decoder
    static void Create();
    void Shutdown();
    void Update(f32 time);
    void Draw();
    void WaitForClosedVideos();

    void AddPlayer(StringId channel, VideoConsumer* x);
    void RemovePlayer(const StringId& channel, VideoConsumer* x);
    void ShowPlayer(const StringId& channel, VideoConsumer* x);
    void HidePlayer(const StringId& channel, VideoConsumer* x);

    void Add(PleoTextureGraphicComponent* x);
    void Remove(PleoTextureGraphicComponent* x);
    // The video of the component's channel
    void Show(PleoTextureGraphicComponent* x);
    void Hide(PleoTextureGraphicComponent* x);

    videodecoder::Facade* GetDecoder() const;
    // Of all components that show the channel
    void SetAlpha(StringId channel, f32 alpha);
    void Zoom(const StringId& channel, const Vec2& position, f32 zoom, f32 aspect);

    void Add(PleoComponent* x);
    void Remove(PleoComponent* x);

    void SetLogLevel(u32 x);

private:
    VideoMemory m_memory;
    VideoLogger m_logger;
    VideoThreads m_threads;
    VideoTextures* m_textures;
    VideoChannels* m_channels;
    Vector<PleoComponent*> m_components;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_MANAGER_H

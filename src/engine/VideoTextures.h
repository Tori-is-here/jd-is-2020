#ifndef ENGINE_VIDEO_TEXTURES_H
#define ENGINE_VIDEO_TEXTURES_H

#include "EngineTypes.h"
#include "StringId.h"
#include "TextureReference.h"

namespace engine {

class PleoTextureGraphicComponent;

// The textures with the pictures of the videos, and the components that show
// them. The names are guesses
class VideoTextures {
public:
    VideoTextures();
    ~VideoTextures();

    void Add(PleoTextureGraphicComponent* x);
    void Remove(PleoTextureGraphicComponent* x);
    void Show(PleoTextureGraphicComponent* x);
    void Hide(PleoTextureGraphicComponent* x);
    // Which texture has the channel's pictures
    void Bind(StringId channel, const TextureReference& texture);
    void Unbind(StringId channel);
    void Unk325784(StringId channel, void* x);
    void Unk32581C();

private:
    u8 m_unk0[0xC];
};

}  // namespace engine

#endif  // ENGINE_VIDEO_TEXTURES_H

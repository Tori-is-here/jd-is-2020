#ifndef ENGINE_VIDEO_TEXTURES_H
#define ENGINE_VIDEO_TEXTURES_H

#include "EngineTypes.h"
#include "StringId.h"
#include "TextureReference.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class Material;
class PleoTextureGraphicComponent;
struct TextureLayer;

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
    void SetAlpha(StringId channel, f32 alpha);
    // Shows only a part of the video
    void Zoom(const StringId& channel, const Vec2& position, f32 zoom, f32 aspect);

private:
    static const u32 c_startCapacity = 4;

    struct Channel {
        static const u32 c_startCapacity = 2;
        static const s32 c_textureCount = 8;

        Channel(StringId id) : m_id(id)
        {
            m_shown = NULL;
            m_components.Reserve(c_startCapacity);
        }

        void Zoom(const Vec2& position, f32 zoom, f32 aspect);
        void AddCutout(Material& material, TextureLayer& layer);
        bbool IsShown(const PleoTextureGraphicComponent* x) const { return m_shown == x; }
        void SetShown(PleoTextureGraphicComponent* x);
        void Apply();
        bbool IsUnused() const;

        StringId m_id;
        Vector<PleoTextureGraphicComponent*> m_components;
        PleoTextureGraphicComponent* m_shown;
        // For each use of a material
        struct Textures {
            TextureReference m_data[c_textureCount];
        } m_textures;
    };

    Channel* Add(StringId id);
    Channel* Find(StringId id) const;

    static void Zoom(TextureLayer& layer, const Vec2& position, f32 aspect, f32 zoom);

    Vector<Channel*> m_channels;
};

}  // namespace engine

#endif  // ENGINE_VIDEO_TEXTURES_H

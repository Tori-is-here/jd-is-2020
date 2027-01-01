#ifndef ENGINE_TEXTURE_REFERENCE_H
#define ENGINE_TEXTURE_REFERENCE_H

#include "EngineTypes.h"

namespace engine {

class Texture;

// Refers to a picture
class TextureReference {
public:
    // Refers to nothing
    static const TextureReference c_none;

    TextureReference() : m_texture(NULL) {}
    TextureReference(Texture* texture) : m_texture(texture) {}
    TextureReference(const TextureReference& x) : m_texture(x.m_texture) {}

    TextureReference& operator=(const TextureReference& x)
    {
        m_texture = x.m_texture;
        return *this;
    }

    bbool operator==(const TextureReference& x) const { return m_texture == x.m_texture; }

    Texture* Get() const { return m_texture; }
    void Clear() { m_texture = NULL; }
    bbool IsValid() const { return m_texture != NULL; }

private:
    Texture* m_texture;
};

}  // namespace engine

#endif  // ENGINE_TEXTURE_REFERENCE_H

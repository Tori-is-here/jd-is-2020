#include "ResourceTypes.h"

#include "Engine.h"
#include "Texture.h"

namespace engine {

TextureHermesCache::TextureHermesCache(const ResourceKey& key) : m_texture(NULL), m_source(key) {}

TextureHermesCache::~TextureHermesCache() { UnloadData(); }

void TextureHermesCache::UnloadData()
{
    if (m_texture)
    {
        GetResources()->Release(m_texture);
        m_texture = NULL;
    }
}

}  // namespace engine

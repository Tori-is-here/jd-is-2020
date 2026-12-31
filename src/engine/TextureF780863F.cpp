#include "ResourceTypes.h"

#include "Engine.h"
#include "FileCache.h"
#include "GfxAdapter.h"
#include "Image.h"
#include "Texture.h"

namespace engine {

TextureF780863F::TextureF780863F(const ResourceKey& key) : Resource(key), m_texture(NULL) {}

TextureF780863F::~TextureF780863F() { UnloadData(); }

void TextureF780863F::UnloadData()
{
    if (m_texture)
    {
        GetResources()->Release(m_texture);
        m_texture = NULL;
    }
}

bbool TextureF780863F::Load()
{
    bbool result = 0;
    CacheFile* file = GetFileCache()->OpenToRead(GetPath());
    if (file)
    {
        if (file->GetSize())
        {
            u32 size = file->GetSize();
            void* data = Allocate(size, 9);
            if (data)
            {
                u32 done = 0;
                if (file->Read(data, size, &done))
                {
                    Image* image = ReadJpeg(data, done);
                    if (image)
                    {
                        m_texture = GetResources()->Acquire(ResourceType_Texture, ResourceKey());
                        ImageSize imageSize(image->m_width, image->m_height);
                        GetGfx()->CreateImageMemory(m_texture, imageSize);
                        GetGfx()->SetImage(image->m_data, imageSize, m_texture, 0, image->m_dataSize, 0, 0);
                        DestroyImage(image);
                        result = 1;
                    }
                }
                Free(data);
            }
        }
        GetFileCache()->Close(file);
    }
    return result;
}

}  // namespace engine

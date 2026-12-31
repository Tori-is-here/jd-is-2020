#include "ResourceTypes.h"

#include "Engine.h"
#include "File.h"
#include "GfxAdapter.h"
#include "Image.h"
#include "Texture.h"

namespace engine {

enum ImageType {
    ImageType_Jpeg,
    ImageType_Png,
    ImageType_Unknown
};

struct Url : public String8 {
    Url(const String8& x) : String8(x) {}
};

Url GetUrl(const Path& path);

TextureHttp::TextureHttp(const ResourceKey& key) : Resource(key), m_texture(NULL) {}

TextureHttp::~TextureHttp() { UnloadData(); }

static bbool ReadOnline(const Path& path, Vector<u8>& data)
{
    bbool result = 0;
    bbool stop = 0;
    FileError error;
    OnlineFile* file = GetFileServer()->OpenOnline(GetUrl(path), FileMode_Read, &stop, &error);
    if (file)
    {
        if (file->GetSize())
        {
            while (file->IsBusy())
                Sleep(10);
            if (!file->HasFailed())
            {
                data.resize(file->GetSize());
                u32 done = result = 0;
                if (file->Read(&data[0], data.size(), &done))
                {
                    if (done == data.size())
                        result = 1;
                }
            }
        }
        GetFileServer()->Close(file);
    }
    return result;
}

Url GetUrl(const Path& path)
{
    return Url(path.ToString());
}

static inline s32 GetImageType(const Path& path)
{
    String8 extension = path.GetExtension();
    if (extension.Equals("jpg"))
        return ImageType_Jpeg;
    if (extension.Equals("png"))
        return ImageType_Png;
    return ImageType_Unknown;
}

static inline bbool Read(const ResourceKey& key, Vector<u8>& data)
{
    bbool result;
    if (key.m_isFile)
    {
        result = 0;
        BaseFile* file = GetFileServer()->Open(key.m_path, FileMode_Read);
        if (file)
        {
            if (file->GetSize())
            {
                data.resize(file->GetSize());
                u32 done = result = 0;
                if (file->Read(&data[0], data.size(), &done))
                {
                    if (done == data.size())
                        result = 1;
                }
            }
            GetFileServer()->Close(file);
        }
    }
    else
        result = ReadOnline(key.m_path, data);
    return result;
}

static inline bbool MakeJpeg(Texture*& texture, const void* data, u32 dataSize)
{
    bbool result = 0;
    Image* image = ReadJpeg(data, dataSize);
    if (image)
    {
        texture = GetResources()->Acquire(ResourceType_Texture, ResourceKey());
        ImageSize size(image->m_width, image->m_height);
        GetGfx()->CreateImageMemory(texture, size);
        result = GetGfx()->SetImage(image->m_data, size, texture, 0, image->m_dataSize, 0, 0);
        DestroyImage(image);
    }
    return result;
}

static inline bbool MakePng(Texture*& texture, const void* data, u32 dataSize)
{
    bbool result = 0;
    Image* image = ReadPng(data, dataSize);
    if (image)
    {
        texture = GetResources()->Acquire(ResourceType_Texture, ResourceKey());
        ImageSize size(image->m_width, image->m_height);
        GetGfx()->CreateImageMemory(texture, size);
        result = GetGfx()->SetImage(image->m_data, size, texture, 1, image->m_dataSize, 0, 1);
        DestroyImage(image);
    }
    return result;
}

static inline bbool Make(Texture*& texture, s32 type, Vector<u8>& data)
{
    bbool result = 0;
    if (data.size())
    {
        switch (type)
        {
        case ImageType_Jpeg:
            result = MakeJpeg(texture, &data[0], data.size());
            break;
        case ImageType_Png:
            result = MakePng(texture, &data[0], data.size());
            break;
        }
    }
    return result;
}

bbool TextureHttp::Load()
{
    if (!IsLoaded() && HasLoadingUsers())
    {
        s32 type = GetImageType(GetPath());
        Vector<u8> data;
        bbool result = type != ImageType_Unknown;
        result = result && Read(GetKey(), data);
        result = result && Make(m_texture, type, data);
        return result;
    }
    return 1;
}

void TextureHttp::UnloadData()
{
    if (m_texture)
    {
        GetResources()->Release(m_texture);
        m_texture = NULL;
    }
}

}  // namespace engine

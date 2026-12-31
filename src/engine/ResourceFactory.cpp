#include "ResourceFactory.h"

#include "MoveGestureResource.h"
#include "MusicPartResource.h"
#include "ResourceTypes.h"
#include "Sound.h"
#include "SoundResource.h"
#include "StreamResource.h"
#include "Texture.h"

namespace engine {

Resource* ResourceFactory::CreateTexture(const ResourceKey& key)
{
    return new (MemoryId_World) Texture(key.m_path);
}

Resource* ResourceFactory::CreateBlankTexture(const ResourceKey& key)
{
    Resource* x;
    if (key.m_path.IsDefault())
    {
        String8 name;
        x = new (MemoryId_World) BlankTexture(Path(name, 0));
    }
    else
        x = new (MemoryId_World) BlankTexture(key.m_path);
    return x;
}

Resource* ResourceFactory::CreateTextureHttp(const ResourceKey& key)
{
    return new (MemoryId_World) TextureHttp(key);
}

Resource* ResourceFactory::CreateTextureF780863F(const ResourceKey& key)
{
    return new (MemoryId_World) TextureF780863F(key);
}

Resource* ResourceFactory::CreateTextureHermesCache(const ResourceKey& key)
{
    return new (MemoryId_World) TextureHermesCache(key);
}

Resource* ResourceFactory::CreateSound(const ResourceKey& key)
{
    return new (MemoryId_World) Sound(key.m_path);
}

Resource* ResourceFactory::CreateSoundStream(const ResourceKey& key)
{
    return new (MemoryId_World) StreamResource(key.m_path);
}

Resource* ResourceFactory::CreateVideoHttp(const ResourceKey& key)
{
    return new (MemoryId_World) VideoHttpResource(key);
}

Resource* ResourceFactory::CreatePleoDashMpd(const ResourceKey& key)
{
    return new (MemoryId_World) PleoDashMpdResource(key);
}

Resource* ResourceFactory::CreateMoveGesture(const ResourceKey& key)
{
    return new (MemoryId_World) MoveGestureResource(key.m_path);
}

Resource* ResourceFactory::CreateAnimSkeleton(const ResourceKey& key)
{
    return new (MemoryId_World) AnimSkeletonResource(key.m_path);
}

Resource* ResourceFactory::CreateAnimPatchBank(const ResourceKey& key)
{
    return new (MemoryId_World) AnimPatchBankResource(key.m_path);
}

Resource* ResourceFactory::CreateAnimTrack(const ResourceKey& key)
{
    return new (MemoryId_World) AnimTrackResource(key.m_path);
}

Resource* ResourceFactory::CreateAnimMeshVertex(const ResourceKey& key)
{
    return new (MemoryId_World) AnimMeshVertexResource(key.m_path);
}

Resource* ResourceFactory::CreateMusicPart(const ResourceKey& key)
{
    return new (MemoryId_World) MusicPartResource(key.m_path);
}

Resource* ResourceFactory::CreateMusicTrack(const ResourceKey& key)
{
    return new (MemoryId_World) SoundResource(key.m_path);
}

Resource* ResourceFactory::CreateMesh3D(const ResourceKey& key)
{
    return new (MemoryId_World) Mesh3DResource(key.m_path);
}

Resource* ResourceFactory::CreateSkeleton3D(const ResourceKey& key)
{
    return new (MemoryId_World) Skeleton3DResource(key.m_path);
}

Resource* ResourceFactory::CreateAnimation3D(const ResourceKey& key)
{
    return new (MemoryId_World) Animation3DResource(key.m_path);
}

}  // namespace engine

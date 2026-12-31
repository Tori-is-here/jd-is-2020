#ifndef ENGINE_RESOURCE_FACTORY_H
#define ENGINE_RESOURCE_FACTORY_H

#include "ResourceKey.h"

namespace engine {

class Resource;

// Makes the resources of each type. The names are guesses
class ResourceFactory {
public:
    Resource* CreateTexture(const ResourceKey& key);
    // One that isn't loaded, but drawn into
    Resource* CreateBlankTexture(const ResourceKey& key);
    Resource* CreateTextureHttp(const ResourceKey& key);
    Resource* CreateTextureF780863F(const ResourceKey& key);
    Resource* CreateTextureHermesCache(const ResourceKey& key);
    Resource* CreateSound(const ResourceKey& key);
    Resource* CreateSoundStream(const ResourceKey& key);
    Resource* CreateVideoHttp(const ResourceKey& key);
    Resource* CreatePleoDashMpd(const ResourceKey& key);
    Resource* CreateMoveGesture(const ResourceKey& key);
    Resource* CreateAnimSkeleton(const ResourceKey& key);
    Resource* CreateAnimPatchBank(const ResourceKey& key);
    Resource* CreateAnimTrack(const ResourceKey& key);
    Resource* CreateAnimMeshVertex(const ResourceKey& key);
    Resource* CreateMusicPart(const ResourceKey& key);
    Resource* CreateMusicTrack(const ResourceKey& key);
    Resource* CreateMesh3D(const ResourceKey& key);
    Resource* CreateSkeleton3D(const ResourceKey& key);
    Resource* CreateAnimation3D(const ResourceKey& key);
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_FACTORY_H

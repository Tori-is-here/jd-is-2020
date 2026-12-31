#include "ResourceTypes.h"

#include "AnimMeshVertex.h"
#include "Engine.h"

namespace engine {

AnimSkeletonResource::AnimSkeletonResource(const Path& path) : Resource(path), m_data(NULL), m_unk58(1) {}

AnimSkeletonResource::~AnimSkeletonResource() {}

void AnimSkeletonResource::UnloadData()
{
    delete m_data;
    m_data = NULL;
}

bbool AnimSkeletonResource::Load() { return Load(GetFiles()->GetPlatform()); }

bbool AnimSkeletonResource::Load(const u32& platform) { return GetUnk30C()->LoadSkeleton(this, GetPath(), platform, m_unk58); }

void AnimPatchBankResource::UnloadData()
{
    delete m_data;
    m_data = NULL;
}

bbool AnimPatchBankResource::Load() { return GetUnk30C()->LoadPatchBank(this, GetPath(), m_unk58); }

AnimTrackResource::AnimTrackResource(const Path& path) : Resource(path), m_data(NULL)
{
    m_unk54 = 1;
}

AnimTrackResource::~AnimTrackResource()
{
    if (m_data)
        UnloadData();
}

void AnimTrackResource::UnloadData()
{
    delete m_data;
    m_data = NULL;
}

bbool AnimTrackResource::Load()
{
    if (IsLoaded() && m_data)
        return 1;
    bbool result = GetUnk30C()->LoadTrack(this, GetPath(), m_unk54);
    if (!result)
        return 0;
    return result;
}

void AnimMeshVertexResource::UnloadData()
{
    delete m_data;
    m_data = NULL;
}

bbool AnimMeshVertexResource::Load()
{
    if (IsLoaded() && m_data)
        return 1;
    AnimMeshVertex* data = new (MemoryId_Animation) AnimMeshVertex;
    if (!data->Load(GetPath(), GetFiles()->GetPlatform(), m_unk58, 1))
    {
        delete data;
        return 0;
    }
    m_data = data;
    return 1;
}

}  // namespace engine

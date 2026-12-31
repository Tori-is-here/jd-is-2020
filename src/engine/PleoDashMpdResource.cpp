#include "ResourceTypes.h"

#include "Engine.h"
#include "PleoDash.h"

namespace engine {

PleoDashMpdResource::PleoDashMpdResource(const ResourceKey& key) : Resource(key), m_data(NULL) {}

PleoDashMpdResource::~PleoDashMpdResource() { UnloadData(); }

void PleoDashMpdResource::UnloadData()
{
    delete m_data;
    m_data = NULL;
}

bbool PleoDashMpdResource::Load()
{
    if (!IsLoaded() && HasLoadingUsers())
    {
        const u32& platform = GetFiles()->GetPlatform();
        Path path(GetPath());
        path.SetExtension(String8("wii.mpd"));
        path = GetFiles()->Resolve(path, platform, 1);
        PleoDashMpd* data = new (Allocate(sizeof(PleoDashMpd), MemoryId_Video)) PleoDashMpd(path);
        if (!data->Load(path, 1))
        {
            delete data;
            return 0;
        }
        m_data = data;
    }
    return 1;
}

}  // namespace engine

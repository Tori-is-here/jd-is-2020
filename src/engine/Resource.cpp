#include "Resource.h"

#include "Engine.h"
#include "Vector.h"

namespace engine {

// The game never uses this
static Vector<Resource*> s_resources;

const TextureReference TextureReference::c_none;

Resource::Resource()
    : m_unk38(0), m_userCount(0), m_loadingUserCount(0), m_unk44(0.0f), m_isLoaded(0), m_unk4C(0), m_unk50(0)
{
}

Resource::Resource(const ResourceKey& key)
    : m_key(key),
      m_unk38(0),
      m_userCount(0),
      m_loadingUserCount(0),
      m_unk44(0.0f),
      m_isLoaded(0),
      m_unk4C(0),
      m_unk50(0)
{
    if (m_key.m_isFile)
        m_file = GetFiles()->Resolve(key.m_path, 1);
}

Resource::Resource(const Path& path)
    : m_key(path),
      m_unk38(0),
      m_userCount(0),
      m_loadingUserCount(0),
      m_unk44(0.0f),
      m_isLoaded(0),
      m_unk4C(0),
      m_unk50(0)
{
    if (m_key.m_isFile)
        m_file = GetFiles()->Resolve(path, 1);
}

Resource::~Resource() {}

void Resource::AddUser() { ++m_userCount; }

void Resource::RemoveUser() { --m_userCount; }

void Resource::AddLoadingUser() { ++m_loadingUserCount; }

void Resource::RemoveLoadingUser() { --m_loadingUserCount; }

void Resource::Unload()
{
    UnloadData();
    m_isLoaded = 0;
}

bbool Resource::HasNoFile() const
{
    if (m_key.m_isFile)
        return m_file.IsDefault();
    return 1;
}

void Resource::ClearUnk38() { SetUnk38(0); }

void Resource::SetUnk38(s32 x) { m_unk38 = x; }

}  // namespace engine

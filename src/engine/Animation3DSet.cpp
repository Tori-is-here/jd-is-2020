#include "Animation3D.h"

#include "ResourceKey.h"
#include "ResourceSet.h"
#include "Serializer.h"

namespace engine {

void Animation3DSet_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DSet_Template::SerializeMembers(Serializer& serializer, u32 flags) { SerializeVector(serializer, m_animations, flags); }

void Animation3DSet_Template::Load(ResourceSet* resources)
{
    for (u32 i = 0; i < m_animations.size(); ++i)
    {
        Animation3DDescription& animation = m_animations[i];
        TextureReference reference = resources->Load(ResourceType_Animation3D, ResourceKey(animation.m_path));
        animation.m_animation = reference;
    }
}

void Animation3DSet::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DSet::SerializeMembers(Serializer& serializer, u32 flags) { SerializeVector(serializer, m_own, flags); }

Animation3DSet::Animation3DSet() : m_template(NULL) {}

Animation3DSet::~Animation3DSet() { Clear(); }

void Animation3DSet::Init(const Animation3DSet_Template* x)
{
    Clear();
    m_template = const_cast<Animation3DSet_Template*>(x);
    Vector<Animation3DDescription>& animations = m_template->m_animations;
    for (Vector<Animation3DDescription>::Iterator i = animations.begin(); i != animations.end(); ++i)
    {
        Animation3DTrack* track = new (MemoryId_Animation) Animation3DTrack;
        track->m_definition = &*i;
        m_tracks.push_back(track);
    }
}

void Animation3DSet::Clear()
{
    for (Vector<Animation3DTrack*>::Iterator i = m_tracks.begin(); i != m_tracks.end(); ++i)
    {
        if (*i)
            delete *i;
    }
    m_tracks.clear();
    m_template = NULL;
}

bbool Animation3DSet::UpdateLoaded()
{
    Animation3DSet_Template* x = m_template;
    bbool result;
    if (x->m_isLoaded)
        return 1;
    String8 missing;
    x->m_isLoaded = 1;
    for (Animation3DDescription* i = x->m_animations.begin().m_p; i != x->m_animations.end().m_p; ++i)
        x->m_isLoaded = x->m_isLoaded && i->Load(missing);
    result = x->m_isLoaded;
    return result;
}

bbool Animation3DSet::IsLoaded() const { return m_template->IsLoaded(); }

void Animation3DSet::AddOwn()
{
    for (Vector<Animation3DDescription>::Iterator i = m_own.begin(); i != m_own.end(); ++i)
    {
        Animation3DTrack* track = new (MemoryId_Animation) Animation3DTrack;
        track->m_definition = &*i;
        AddTrack(track);
    }
}

void Animation3DSet::AddTrack(Animation3DTrack* x) { m_tracks.push_back(x); }

Animation3DTrack* Animation3DSet::GetTrack(s32 i) const
{
    if (i < 0 || i > s32(m_tracks.size()))
        return NULL;
    return i < s32(m_tracks.size()) ? m_tracks[i] : NULL;
}

s32 Animation3DSet::FindTrack(const StringId& name) const
{
    for (u32 i = 0; i < m_tracks.size(); ++i)
    {
        if (m_tracks[i]->m_definition->m_name == name)
            return i;
    }
    return -1;
}

}  // namespace engine

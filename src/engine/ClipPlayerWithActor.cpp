#include "Actor.h"
#include "SpawnActorClip.h"
#include "Tape.h"

namespace engine {

static Vector<Actor*> s_actors(16);

static inline Actor* GetActor(const ObjectReference& x)
{
    void* object = x.Get();
    return object ? static_cast<Actor*>(object) : NULL;
}

ClipPlayerWithActor::ClipPlayerWithActor(Clip* clip) : ClipPlayer(clip) {}

const Vector<Actor*>& ClipPlayerWithActor::GetActors()
{
    s_actors.clear();
    u32 count = static_cast<ClipWithActor*>(m_clip)->GetActors().size();
    m_actors.resize(count);
    for (u32 i = 0; i < count; ++i)
    {
        if (!GetActor(m_actors[i]) || GetActor(m_actors[i])->IsRemoving())
            FindActor(i);
        if (GetActor(m_actors[i]) && !GetActor(m_actors[i])->IsRemoving())
            s_actors.push_back(GetActor(m_actors[i]));
    }
    return s_actors;
}

void ClipPlayerWithActor::FindActor(u32 i)
{
    u32 index = static_cast<ClipWithActor*>(m_clip)->GetActors()[i];
    const ObjectPath& path = m_player->GetTape()->GetActorPath(index);
    if (path.IsEmpty())
        return;
    if (path.GetLevels().size() == 0)
    {
        if (strcmp(path.GetName().CStr(), "(self)") == 0)
        {
            ObjectReference self = m_player->GetActor();
            if (GetActor(self))
            {
                m_actors[i] = self;
                return;
            }
        }
        const String8& tape = GetTapeName();
        u32 count = m_player->GetClipCount();
        for (u32 j = 0; j < count; ++j)
        {
            ClipPlayer* clip = m_player->GetClip(j);
            SpawnActorClipPlayer* spawn = static_cast<SpawnActorClipPlayer*>(clip);
            if (clip && clip->IsClass(SpawnActorClipPlayer::c_id))
            {
                if (spawn->IsActor(tape, path.GetName()))
                {
                    ObjectReference actor = spawn->GetActor();
                    if (GetActor(actor))
                        m_actors[i] = actor;
                    return;
                }
            }
        }
    }
    ObjectReference actor = ObjectReference(GetProvider()->FindActor(path));
    if (GetActor(actor))
        m_actors[i] = actor;
}

ActorProvider* ClipPlayerWithActor::GetProvider() { return m_player->GetProvider(GetClipId()); }

const String8& ClipPlayerWithActor::GetTapeName() const { return m_player->GetName(); }

void ClipPlayerWithActor::Clear()
{
    ClipPlayer::Clear();
    m_actors.clear();
}

u32 ClipPlayerWithActor::GetClassId() const { return c_id; }

bbool ClipPlayerWithActor::IsClass(u32 id) const
{
    if (id == c_id)
        return 1;
    return ClipPlayer::IsClass(id);
}

}  // namespace engine

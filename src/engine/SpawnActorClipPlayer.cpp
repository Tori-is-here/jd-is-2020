#include "SpawnActorClip.h"

#include "Actor.h"
#include "Engine.h"
#include "Scene.h"
#include "SpawnInfo.h"
#include "Tape.h"
#include "WorldManager.h"

namespace engine {

static inline Vec2 ToVec2(const Vec3& x) { return Vec2(reinterpret_cast<const Vec2&>(x)); }

static inline bbool IsDifferent(const Vec2& a, const Vec2& b)
{
    bbool result = 0;
    if (a.m_x != b.m_x || a.m_y != b.m_y)
        result = 1;
    return result;
}

static inline Actor* GetActor(const ObjectReference& x)
{
    void* object = x.Get();
    return object ? static_cast<Actor*>(object) : NULL;
}

inline String8 MakeActorName(const String8& tape, const String8& name)
{
    String8 result;
    result.SetFormat("%s%c%s", tape.CStr(), ':', name.CStr());
    return result;
}

u32 SpawnActorClipPlayer::GetClipId() const { return SpawnActorClip::c_id; }

SpawnActorClipPlayer::SpawnActorClipPlayer(Clip* clip) : ClipPlayer(clip), m_scene(NULL), m_resources(NULL) {}

void SpawnActorClipPlayer::Prepare() { CreateActor(); }

void SpawnActorClipPlayer::Release() { RemoveActor(); }

void SpawnActorClipPlayer::Start() { Show(); }

void SpawnActorClipPlayer::Stop() { Hide(); }

void SpawnActorClipPlayer::Hide()
{
    Actor* actor = GetActor();
    if (actor)
        actor->Disable();
}

void SpawnActorClipPlayer::Show()
{
    Actor* actor = GetActor();
    if (actor)
        actor->Enable();
}

SpawnActorClipPlayer::~SpawnActorClipPlayer() { RemoveActor(); }

String8 SpawnActorClipPlayer::GetActorName() const
{
    SpawnActorClip* clip = static_cast<SpawnActorClip*>(m_clip);
    if (!clip)
        return String8("");
    return MakeActorName(m_player->GetName(), clip->GetName());
}

bbool SpawnActorClipPlayer::IsActor(const String8& tape, const String8& name) const
{
    SpawnActorClip* clip = static_cast<SpawnActorClip*>(m_clip);
    bbool isActor = (clip ? clip->GetName() == name : name.IsEmpty()) != 0;
    if (isActor)
        isActor = m_player->GetName() == tape;
    return isActor;
}

void SpawnActorClipPlayer::CreateActor()
{
    SpawnActorClip* clip = static_cast<SpawnActorClip*>(m_clip);
    if (m_actor.GetHandle().IsValid())
        return;
    Actor* parent = NULL;
    Handle parentHandle;
    if (!clip->GetParent().IsEmpty())
    {
        parentHandle = m_player->GetProvider(SpawnActorClip::GetId())->FindActor(clip->GetParent()).GetHandle();
        parent = engine::GetActor(ObjectReference(parentHandle));
    }
    const String8& parentName = clip->GetParent().GetName();
    if (!parent && !parentName.IsEmpty())
    {
        // It can be an actor of another clip
        for (u32 i = 0; i < m_player->GetClipCount(); ++i)
        {
            SpawnActorClipPlayer* other = DynamicCast<SpawnActorClipPlayer>(m_player->GetClip(i), SpawnActorClipPlayer::c_id);
            if (other)
            {
                SpawnActorClip* otherClip = static_cast<SpawnActorClip*>(other->m_clip);
                if (otherClip->GetName() == parentName)
                {
                    if (!other->m_actor.GetHandle().IsValid())
                        other->CreateActor();
                    parentHandle = other->m_actor.GetHandle();
                    parent = engine::GetActor(ObjectReference(parentHandle));
                }
            }
        }
    }
    Vec3 origin(0.0f, 0.0f, 0.0f);
    if (parent)
        origin = parent->GetPosition();
    SpawnInfoReference reference = SpawnInfoReference::Create();
    SpawnInfo& info = *reference.Get();
    Vec3 position = origin + clip->GetPosition();
    info.m_position = position;
    info.m_scene = m_scene ? ObjectReference(m_scene->GetHandle()) : ObjectReference();
    info.m_path = clip->GetPath();
    info.m_isLoaded = 1;
    info.m_resources = m_resources;
    String8 name = GetActorName();
    info.m_name = name;
    info.m_parent = ObjectReference(parentHandle);
    info.m_keepsDepth = 0;
    info.m_isDisabled = 1;
    Actor* actor = GetWorldManager()->Spawn(reference);
    if (actor)
    {
        actor->SetSaved(0);
        m_actor = actor->GetHandle();
    }
}

void SpawnActorClipPlayer::RemoveActor()
{
    if (GetActor())
    {
        GetActor()->Enable();
        GetActor()->Unbind();
        GetActor()->SetName("<EMPTY>");
        GetActor()->Remove();
    }
    m_actor = ObjectReference();
}

void SpawnActorClipPlayer::Refresh()
{
    if (!HasActor())
        return;
    Actor* actor = GetActor();
    SpawnActorClip* clip = static_cast<SpawnActorClip*>(m_clip);
    bbool hasNameChanged = !(actor->GetName() == GetActorName());
    ObjectReference parent = m_player->GetProvider(SpawnActorClip::GetId())->FindActor(clip->GetParent());
    Actor* parentActor = engine::GetActor(parent);
    Actor* oldParent = engine::GetActor(actor->GetParentReference());
    bbool hasParentChanged = oldParent != parentActor;
    Vec2 oldPosition = ToVec2(actor->GetInitialLocalPosition());
    Vec2 position = ToVec2(clip->GetPosition());
    bbool hasMoved = IsDifferent(oldPosition, position);
    if (hasNameChanged || hasMoved || hasParentChanged)
    {
        RemoveActor();
        CreateActor();
    }
}

bbool SpawnActorClipPlayer::HasActor() const { return GetActor() != NULL; }

void SpawnActorClipPlayer::Update(f64 ticks)
{
    Actor* actor = GetActor();
    if (actor && actor->IsLoaded() && actor->GetCell() && m_scene)
        actor->GetCell()->SetUnk8(m_scene->GetUnk110());
}

bbool SpawnActorClipPlayer::IsReady(f64 start, f64 length)
{
    Actor* actor = GetActor();
    if (!actor)
        return 0;
    if (!actor->GetUnk8_6())
        actor->Unk318550();
    actor->Unk318610();
    return actor->IsLoaded();
}

}  // namespace engine

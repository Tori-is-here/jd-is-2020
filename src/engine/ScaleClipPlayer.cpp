#include "ScaleClip.h"

#include "Actor.h"

namespace engine {

u32 ScaleClipPlayer::GetClipId() const { return ScaleClip::c_id; }

u32 SizeClipPlayer::GetClipId() const { return SizeClip::c_id; }

void SizeClipPlayer::Update(f64 ticks)
{
    SizeClip* clip = static_cast<SizeClip*>(m_clip);
    CurveValues<2> values;
    SetValues(values, clip->GetX(), clip->GetY(), ticks);
    AvoidZero(values);
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        Actor* actor = actors[i];
        Vec2 current = actor->GetLocalScale();
        Vec2 scale = AddValues(values, current, Vec2::c_zero);
        actor->SetLocalScale(scale);
    }
}

void SizeClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Vec2 scale = (*i)->GetInitialScale();
        (*i)->SetScale(scale);
    }
}

}  // namespace engine

#include "ProportionClip.h"

#include "Actor.h"

namespace engine {

u32 ProportionClipPlayer::GetClipId() const { return ProportionClip::c_id; }

void ProportionClipPlayer::Update(f64 ticks)
{
    ProportionClip* clip = static_cast<ProportionClip*>(m_clip);
    CurveValues<2> values;
    SetValues(values, clip->GetX(), clip->GetY(), ticks);
    AvoidZero(values);
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        Actor* actor = actors[i];
        Vec2 current = actor->GetLocalScale();
        current /= actor->GetInitialLocalScale();
        Vec2 scale = AddValues(values, current, Vec2::c_zero);
        scale *= actor->GetInitialLocalScale();
        actor->SetLocalScale(scale);
    }
}

void ProportionClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
        (*i)->SetLocalScale((*i)->GetInitialLocalScale());
}

void AvoidZero(CurveValues<2>& values)
{
    for (u32 i = 0; i < 2; ++i)
    {
        if (values.m_values[i] > -1e-5f && values.m_values[i] < 1e-5f)
            values.m_values[i] = 1e-5f;
    }
}

}  // namespace engine

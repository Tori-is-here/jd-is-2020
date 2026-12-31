#include "TranslationClip.h"

#include "Actor.h"

namespace engine {

u32 TranslationClipPlayer::GetClipId() const { return TranslationClip::c_id; }

TranslationClipPlayer::TranslationClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}

void TranslationClipPlayer::Update(f64 ticks)
{
    TranslationClip* clip = static_cast<TranslationClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetX(), clip->GetY(), clip->GetZ(), ticks);
    Move(values);
}

void TranslationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    TranslationClip* clip = static_cast<TranslationClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetX(), clip->GetY(), clip->GetZ(), 0.0f);
    Move(values);
}

void TranslationClipPlayer::Move(CurveValues<3>& values)
{
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        Actor* actor = actors[i];
        Vec3 current = actor->GetLocalPosition();
        Vec3 position = AddValues(values, current, actor->GetInitialLocalPosition());
        actor->SetLocalPosition(position);
        actor->UpdateChildren();
    }
}

}  // namespace engine

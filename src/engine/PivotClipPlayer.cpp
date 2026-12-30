// The functions of the maps are all inlined here
#pragma inline_depth(1024)

#include "PivotClip.h"

#include "Actor.h"
#include "MaterialGraphicComponent.h"

namespace engine {

template <class T>
static bbool HasComponent(Actor* actor)
{
    return actor->GetComponent<T>() != NULL;
}

u32 PivotClipPlayer::GetClipId() const { return PivotClip::c_id; }

void PivotClipPlayer::Update(f64 ticks)
{
    PivotClip* clip = static_cast<PivotClip*>(m_clip);
    if (IsActive())
    {
        CurveValues<2> values;
        SetValues(values, clip->GetX(), clip->GetY(), ticks);
        SetAnchor(clip->GetAnchor(), values);
    }
}

void PivotClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    if (m_positions.GetCount() == 0)
        return;
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        if (HasComponent<MaterialGraphicComponent>(actor) && m_positions.Contains(actor))
            actor->MoveTo(m_positions[actor]);
    }
}

void PivotClipPlayer::SetAnchor(s32 anchor, CurveValues<2>& values)
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>();
        if (graphic && anchor != 11)
        {
            if (anchor == MaterialGraphicComponent::Anchor_Custom)
                graphic->SetCustomAnchor(AddValues(values, graphic->GetCustomAnchor(), Vec2::c_zero));
            else
                graphic->SetAnchor(anchor);
        }
    }
}

void PivotClipPlayer::Start()
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>();
        if (graphic)
        {
            m_anchors.AddNew(actor, graphic->GetAnchor());
            m_positions.AddNew(actor, actor->GetPosition());
            m_initialPositions.AddNew(actor, actor->GetInitialPosition());
        }
    }
}

#pragma inline_depth(smart)

void PivotClipPlayer::Stop()
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>();
        if (graphic && m_anchors.Contains(actor))
        {
            graphic->SetAnchor(m_anchors[actor]);
            actor->SetInitialPosition(m_initialPositions[actor]);
        }
    }
    m_anchors.clear();
}

}  // namespace engine

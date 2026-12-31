#include "AlphaClip.h"

#include "Actor.h"
#include "CurveValues.h"
#include "Frise.h"
#include "GraphicComponent.h"
#include "Scene.h"
#include "SubSceneActor.h"
#include "UITextBox.h"

namespace engine {

u32 AlphaClipPlayer::GetClipId() const { return AlphaClip::c_id; }

static void SetActorAlpha(Actor* actor, f32 alpha)
{
    if (GraphicComponent* graphic = actor->GetComponent<GraphicComponent>())
        graphic->SetAlpha(alpha);
    else if (UITextBox* text = actor->GetComponent<UITextBox>())
        text->SetAlpha(alpha);
}

// Also changes everything in a scene
static void SetAlphaOfAll(Actor* actor, f32 alpha)
{
    SubSceneActor* subScene = DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id);
    if (subScene)
    {
        Scene* scene = subScene->GetSubScene();
        for (u32 i = 0; i < scene->GetFrises().size(); ++i)
            scene->GetFrises()[i]->SetAlpha(alpha);
        scene = subScene->GetSubScene();
        for (u32 i = 0; i < scene->GetActors().size(); ++i)
            SetAlphaOfAll(scene->GetActors()[i], alpha);
    }
    else
        SetActorAlpha(actor, alpha);
}

void AlphaClipPlayer::Update(f64 ticks)
{
    AlphaClip* clip = static_cast<AlphaClip*>(m_clip);
    CurveValues<1> values;
    SetValues(values, clip->GetAlpha(), ticks);
    if (values.m_isSet[0])
        SetAlpha(values.m_values[0]);
}

void AlphaClipPlayer::SetAlpha(f32 alpha)
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
        SetAlphaOfAll(*i, alpha);
}

void AlphaClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    SetAlpha(1.0f);
}

}  // namespace engine

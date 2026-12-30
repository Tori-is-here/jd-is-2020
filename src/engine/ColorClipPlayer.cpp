#include "ColorClip.h"

#include "Actor.h"
#include "ClearColorComponent.h"
#include "Frise.h"
#include "GraphicComponent.h"
#include "Scene.h"
#include "SubSceneActor.h"
#include "UITextBox.h"

namespace engine {

u32 ColorClipPlayer::GetClipId() const { return ColorClip::c_id; }

ColorClipPlayer::ColorClipPlayer(Clip* clip) : ClipPlayerWithActor(clip) {}

void ColorClipPlayer::Update(f64 ticks)
{
    ColorClip* clip = static_cast<ColorClip*>(m_clip);
    if (!clip->IsEmpty())
    {
        CurveValues<3> values;
        SetValues(values, clip->GetRed(), clip->GetGreen(), clip->GetBlue(), ticks);
        SetColor(values);
    }
}

static inline void ChangeColor(Color& color, const CurveValues<3>& values)
{
    if (values.m_isSet[0])
        color.m_r = values.m_values[0];
    if (values.m_isSet[1])
        color.m_g = values.m_values[1];
    if (values.m_isSet[2])
        color.m_b = values.m_values[2];
}

static void SetActorColor(Actor* actor, const CurveValues<3>& values)
{
    if (GraphicComponent* graphic = actor->GetComponent<GraphicComponent>())
    {
        Color color = graphic->GetColor();
        ChangeColor(color, values);
        graphic->SetColor(color);
    }
    else if (UITextBox* text = actor->GetComponent<UITextBox>())
    {
        Color color = text->GetColor();
        ChangeColor(color, values);
        text->SetColor(color);
    }
    else if (ClearColorComponent* clear = actor->GetComponent<ClearColorComponent>())
    {
        Color color = clear->GetClearColor();
        ChangeColor(color, values);
        clear->SetClearColor(color);
    }
}

// Also changes everything in a scene
static void SetColorOfAll(Actor* actor, const CurveValues<3>& values)
{
    SubSceneActor* subScene = DynamicCast<SubSceneActor>(actor);
    if (subScene)
    {
        Scene* scene = subScene->GetSubScene();
        for (u32 i = 0; i < scene->GetFrises().size(); ++i)
        {
            Frise* frise = scene->GetFrises()[i];
            Color color = frise->GetColor();
            ChangeColor(color, values);
            frise->SetColor(color);
        }
        scene = subScene->GetSubScene();
        for (u32 i = 0; i < scene->GetActors().size(); ++i)
            SetColorOfAll(scene->GetActors()[i], values);
    }
    else
        SetActorColor(actor, values);
}

void ColorClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    ColorClip* clip = static_cast<ColorClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetRed(), clip->GetGreen(), clip->GetBlue(), 1.0f);
    SetColor(values);
}

void ColorClipPlayer::SetColor(const CurveValues<3>& values)
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
        SetColorOfAll(*i, values);
}

}  // namespace engine

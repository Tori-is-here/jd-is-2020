#include "AnimationClip.h"

#include <math.h>

#include "Actor.h"
#include "AnimLightComponent.h"

namespace engine {

u32 AnimationClipPlayer::GetClipId() const { return AnimationClip::c_id; }

static s32 GetTime(const AnimationClip* clip, f64 ticks)
{
    return 0.5f + (s32(ticks) * clip->GetSpeed() + clip->GetFirstFrame());
}

// The frame that has to be shown at a time
static u32 GetFrame(const AnimationTrack* track, const AnimationClip* clip, f64 ticks)
{
    const AnimationDefinition* definition = track->m_definition;
    u32 count = f32(floor(0.5f + (definition->GetEnd() - definition->GetStart()) / (1.0f / 60.0f)));
    s32 frame = GetTime(clip, ticks);
    if (count == 0)
        return 0;
    if (clip->IsLooped())
        return frame % count;
    return Min<s32>(count, Max<s32>(frame, 0));
}

void AnimationClipPlayer::Update(f64 ticks)
{
    AnimationClip* clip = static_cast<AnimationClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        Actor* actor = actors[i];
        AnimLightComponent* component = actor ? actor->GetComponent<AnimLightComponent>() : NULL;
        if (actor && actor->IsLoaded() && component && component->IsReady())
        {
            AnimationSet* set = component->GetAnimationSet();
            AnimationTrack* track;
            if (set && (track = set->GetNamedTrack(StringId(clip->GetName()))) != NULL)
            {
                s32 frame = GetFrame(track, clip, ticks);
                component->ClearAnimations();
                f32 weight = 1.0f;
                component->AddAnimation(StringId(clip->GetName()), weight, 1);
                component->SetSpeed(0.0f);
                component->SetLooped(0);
                component->SetFrame(NULL, frame);
                component->UpdateStates();
            }
        }
    }
}

void AnimationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        Actor* actor = actors[i];
        AnimLightComponent* component = actor ? actor->GetComponent<AnimLightComponent>() : NULL;
        if (actor && actor->IsLoaded() && component && component->IsReady())
        {
            AnimationSet* set = component->GetAnimationSet();
            AnimationTrack* track;
            if (set && (track = set->GetNamedTrack(component->GetDefaultAnimation())) != NULL)
            {
                component->ClearAnimations();
                f32 weight = 1.0f;
                component->AddAnimation(component->GetDefaultAnimation(), weight, 1);
                component->SetSpeed(1.0f);
                component->SetLooped(1);
                component->SetFrame(NULL, 0.0f);
                component->UpdateStates();
            }
        }
    }
}

}  // namespace engine

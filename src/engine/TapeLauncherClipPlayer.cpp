#include "TapeLauncherClip.h"

#include "Actor.h"
#include "TapeCaseComponent.h"

namespace engine {

u32 TapeLauncherClipPlayer::GetClipId() const { return TapeLauncherClip::c_id; }

void TapeLauncherClipPlayer::Start() { Launch(static_cast<TapeLauncherClip*>(m_clip)->GetAction()); }

void TapeLauncherClipPlayer::OnSeek() { Launch(TapeLauncherClip::Action_Stop); }

void TapeLauncherClipPlayer::Launch(s32 action)
{
    TapeLauncherClip* clip = static_cast<TapeLauncherClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
    {
        TapeCase_Component* tapes = actors[i]->GetComponent<TapeCase_Component>();
        if (tapes)
        {
            switch (action)
            {
                case TapeLauncherClip::Action_Play:
                    tapes->Play(clip->GetLabel());
                    break;
                case TapeLauncherClip::Action_Stop:
                    tapes->Stop(clip->GetLabel());
                    break;
            }
        }
    }
}

}  // namespace engine

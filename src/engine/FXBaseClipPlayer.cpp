#include "FXClip.h"

#include "Actor.h"
#include "FxBankComponent.h"
#include "FxControllerComponent.h"

namespace engine {

void FXBaseClipPlayer::SendEvent(const Event& event)
{
    const Vector<Actor*>& actors = GetActors();
    for (Actor* const* i = actors.begin(); i != actors.end(); ++i)
    {
        FXControllerComponent* controller = (*i)->GetComponent<FXControllerComponent>();
        if (controller)
            OnEvent(controller, event);
    }
}

// The game never calls this
FxBankComponent* FXBaseClipPlayer::GetBank(Actor* actor) const { return actor->GetComponent<FxBankComponent>(); }

}  // namespace engine

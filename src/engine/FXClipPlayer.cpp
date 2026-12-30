#include "FXClip.h"

#include "FxControllerComponent.h"

namespace engine {

u32 FXClipPlayer::GetClipId() const { return FXClip::c_id; }

// The game never calls this
bbool FXClipPlayer::HasEffect() const { return !(static_cast<FXClip*>(m_clip)->GetName() == StringId()); }

void FXClipPlayer::Start()
{
    Event event(Event::Type_Start, static_cast<FXClip*>(m_clip)->GetName());
    SendEvent(event);
}

void FXClipPlayer::Stop()
{
    Event event(Event::Type_Stop, static_cast<FXClip*>(m_clip)->GetName());
    SendEvent(event);
}

void FXClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    Event event(Event::Type_Seek, static_cast<FXClip*>(m_clip)->GetName());
    SendEvent(event);
}

void FXClipPlayer::OnEvent(FXControllerComponent* controller, const Event& event)
{
    switch (event.m_type)
    {
    case Event::Type_Start:
        controller->Play(StringId(event.m_name));
        break;
    case Event::Type_Stop:
        controller->Stop(StringId(event.m_name), static_cast<FXClip*>(m_clip)->StopsAtOnce());
        break;
    case Event::Type_Seek:
        controller->Stop(StringId(event.m_name), 1);
        break;
    }
}

}  // namespace engine

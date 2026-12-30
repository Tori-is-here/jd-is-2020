#include "Clip.h"

namespace engine {

ClipPlayer::ClipPlayer() : m_isActive(0), m_player(NULL) { SetClip(NULL); }

ClipPlayer::ClipPlayer(Clip* clip) : m_isActive(0), m_player(NULL) { SetClip(clip); }

bbool ClipPlayer::IsActive() const { return m_isActive; }

void ClipPlayer::OnSeek()
{
    if (m_isActive)
        Stop();
    m_isActive = 0;
}

void ClipPlayer::Clear()
{
    SetClip(NULL);
    m_player = NULL;
    m_isActive = 0;
}

void ClipPlayer::SetProviders(const ActorProviders& providers)
{
    for (ActorProviders::ConstIterator i = providers.GetBegin(); i != providers.GetEnd(); ++i)
        SetProvider(i->m_first, i->m_second);
}

}  // namespace engine

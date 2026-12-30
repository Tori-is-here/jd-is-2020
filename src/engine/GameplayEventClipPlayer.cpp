#include "GameplayEventClip.h"

#include "Tape.h"

namespace engine {

u32 GameplayEventClipPlayer::GetClipId() const { return GameplayEventClip::c_id; }

void GameplayEventClipPlayer::Start() { Notify(1); }

void GameplayEventClipPlayer::Stop() { Notify(0); }

void GameplayEventClipPlayer::Notify(bbool isStart)
{
    TapePlayer* player = m_player;
    while (player->GetParent())
        player = player->GetParent();
    GameplayEventClip* clip = static_cast<GameplayEventClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (u32 i = 0; i < actors.size(); ++i)
        player->Notify(isStart, clip, actors[i]);
    if (actors.size() == 0)
        player->Notify(isStart, clip, NULL);
}

}  // namespace engine

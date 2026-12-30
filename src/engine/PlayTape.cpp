#include <math.h>

#include "BrickPlayer.h"
#include "TapePlayable.h"

namespace engine {

bbool PlayTape(TapePlayer* player, u32 set)
{
    TapeBeat start = Singleton<SceneDataManager>::s_instance->GetTapeBeat(set);
    return PlayTape(player, set, start);
}

bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start)
{
    if (!player)
        return 0;
    Tape::Type type = player->GetTape()->GetType();
    if (type != Tape::Type_Unk0 && type != Tape::Type_Unk1)
        return 0;
    s32 length = f32(ceil(player->GetTape()->GetLength() / c_ticksPerBeat));
    return PlayTape(player, set, start, length);
}

bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start, TapeBeat length)
{
    if (!player)
        return 0;
    Tape::Type type = player->GetTape()->GetType();
    if (type != Tape::Type_Unk0 && type != Tape::Type_Unk1)
        return 0;
    PlayRange range;
    range.m_tapeStart = start;
    range.m_length = length.GetValue();
    range.m_preload = 0;
    Singleton<SceneDataManager>::s_instance->AddPlayable<TapePlayable>(set, range)->SetPlayer(player);
    return 1;
}

}  // namespace engine

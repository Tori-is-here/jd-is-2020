#ifndef ENGINE_MUSIC_POSITION_H
#define ENGINE_MUSIC_POSITION_H

#include "Beat.h"

namespace engine {

class Brick;
class MusicTrackData;

// Where the music of a set is. The name is a guess
struct MusicPosition {
    MusicPosition();

    void Set(Beat beat, const MusicTrackData* data, Brick* brick);

    Beat m_beat;
    const MusicTrackData* m_data;
    Brick* m_brick;  // that the music belongs to
};

}  // namespace engine

#endif  // ENGINE_MUSIC_POSITION_H

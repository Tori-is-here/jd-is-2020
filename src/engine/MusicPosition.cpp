#include "MusicPosition.h"

namespace engine {

MusicPosition::MusicPosition() : m_beat(0.0f), m_data(NULL), m_brick(NULL) {}

void MusicPosition::Set(Beat beat, const MusicTrackData* data, Brick* brick)
{
    m_beat = beat;
    m_data = data;
    m_brick = brick;
}

}  // namespace engine

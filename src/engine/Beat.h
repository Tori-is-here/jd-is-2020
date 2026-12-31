#ifndef ENGINE_BEAT_H
#define ENGINE_BEAT_H

#include "EngineTypes.h"

namespace engine {

// A time in the music of a song. The name is a guess
class Beat {
public:
    Beat(f32 x = 0.0f) : m_value(x) {}
    Beat(const Beat& x) : m_value(x.m_value) {}

    Beat& operator=(const Beat& x)
    {
        m_value = x.m_value;
        return *this;
    }

    Beat operator+(Beat x) const { return Beat(m_value + x.m_value); }
    Beat operator-(Beat x) const { return Beat(m_value - x.m_value); }
    bool operator>(Beat x) const { return m_value > x.m_value; }
    bool operator<(Beat x) const { return m_value < x.m_value; }
    bool operator>=(Beat x) const { return m_value >= x.m_value; }
    bool operator<=(Beat x) const { return m_value <= x.m_value; }
    bool operator==(Beat x) const { return m_value == x.m_value; }
    f32 GetValue() const { return m_value; }

private:
    f32 m_value;
};

class Brick;

// The time of a tape has 24 steps for each beat
const f32 c_ticksPerBeat = 24.0f;

// A beat of a tape, which has the clips that are played one after another
class TapeBeat {
public:
    TapeBeat(s32 x = 0) : m_value(x) {}
    TapeBeat(const TapeBeat& x) : m_value(x.m_value) {}

    TapeBeat& operator=(const TapeBeat& x)
    {
        m_value = x.m_value;
        return *this;
    }

    TapeBeat operator-(const TapeBeat& x) const { return TapeBeat(m_value - x.m_value); }
    TapeBeat operator+(const TapeBeat& x) const { return TapeBeat(m_value + x.m_value); }
    bbool operator>(const TapeBeat& x) const { return m_value > x.m_value; }
    s32 GetValue() const { return m_value; }

private:
    s32 m_value;
};

}  // namespace engine

#endif  // ENGINE_BEAT_H

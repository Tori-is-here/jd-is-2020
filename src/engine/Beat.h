#ifndef ENGINE_BEAT_H
#define ENGINE_BEAT_H

#include "EngineTypes.h"

namespace engine {

// A time in the music of a song. The name is a guess
class Beat {
public:
    Beat(f32 x) : m_value(x) {}
    Beat(const Beat& x) : m_value(x.m_value) {}

    Beat operator+(const Beat& x) const { return Beat(m_value + x.m_value); }
    Beat operator-(const Beat& x) const { return Beat(m_value - x.m_value); }
    bool operator>=(const Beat& x) const { return m_value >= x.m_value; }
    bool operator<=(const Beat& x) const { return m_value <= x.m_value; }
    f32 GetValue() const { return m_value; }

private:
    f32 m_value;
};

}  // namespace engine

#endif  // ENGINE_BEAT_H

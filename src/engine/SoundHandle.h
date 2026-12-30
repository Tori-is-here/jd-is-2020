#ifndef ENGINE_SOUND_HANDLE_H
#define ENGINE_SOUND_HANDLE_H

#include "EngineTypes.h"

namespace engine {

// Refers to a sound that is played
class SoundHandle {
public:
    SoundHandle() NEVER_INLINE : m_id(u32(-1)) {}
    SoundHandle(const SoundHandle& x) : m_id(x.m_id) {}

    bbool IsValid() const { return m_id != u32(-1); }
    void Clear() { m_id = u32(-1); }

private:
    u32 m_id;
};

// How loud something is, in decibels
struct Volume {
    Volume() : m_decibels(0.0f) {}

    f32 m_decibels;
};

// How a sound starts. The names are guesses
struct SoundFade {
    u32 m_type;
    Volume m_volume;
    f32 m_unk8;
};

}  // namespace engine

#endif  // ENGINE_SOUND_HANDLE_H

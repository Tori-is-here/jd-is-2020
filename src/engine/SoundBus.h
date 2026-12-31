#ifndef ENGINE_SOUND_BUS_H
#define ENGINE_SOUND_BUS_H

#include "SoundInstance.h"
#include "StringId.h"

namespace engine {

// How a volume changes over time. The name is a guess
class FadeCurve {
public:
    virtual ~FadeCurve();
    // Both from 0 to 1
    virtual f32 GetValue(f32 x) = 0;
};

// Changes how the voices that play to it sound. The names are guesses
class SoundBus {
public:
    SoundBus();
    virtual ~SoundBus();

    void SetVolume(f32 decibels, f32 time);
    void SetParent(SoundBus* x) { m_parent = x; }

private:
    SoundBus* m_parent;
    u8 m_unk8[0x11C];
};

// A bus of the game's settings
class NamedSoundBus : public SoundBus {
public:
    bbool IsMuted() const { return m_flags & 1; }

private:
    u32 m_flags;
};

}  // namespace engine

#endif  // ENGINE_SOUND_BUS_H

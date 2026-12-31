#ifndef ENGINE_SOUND_HANDLE_H
#define ENGINE_SOUND_HANDLE_H

#include "Beat.h"
#include "EngineTypes.h"

namespace engine {

// Refers to a sound that is played
class SoundHandle {
public:
    static const u32 c_none = 0xFFFFFFFF;

    SoundHandle() NEVER_INLINE : m_id(u32(-1)) {}
    explicit SoundHandle(u32 id) : m_id(id) {}
    SoundHandle(const SoundHandle& x) : m_id(x.m_id) {}
    ~SoundHandle() {}

    SoundHandle& operator=(const SoundHandle& x)
    {
        m_id = x.m_id;
        return *this;
    }

    // One that wasn't used before
    static SoundHandle GetNew();

    bbool operator<(SoundHandle x) const NEVER_INLINE { return m_id < x.m_id; }

    u32 Get() const { return m_id; }
    bbool IsValid() const { return m_id != u32(-1); }
    void Clear() { m_id = u32(-1); }

private:
    static u32 s_next;

    u32 m_id;
};

// How loud something is, in decibels
struct Volume {
    Volume() : m_decibels(0.0f) {}
    Volume(const Volume& x) : m_decibels(x.m_decibels) {}

    f32 Get() const { return m_decibels; }

    f32 m_decibels;
};

// Starts a sound at a beat of the music
struct SoundStart {
    u32 m_set;  // of music
    Beat m_beat;
    f32 m_offset;  // in seconds, if it is too late to start at the beginning
};

}  // namespace engine

#endif  // ENGINE_SOUND_HANDLE_H

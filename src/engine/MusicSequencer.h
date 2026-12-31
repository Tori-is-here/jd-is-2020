#ifndef ENGINE_MUSIC_SEQUENCER_H
#define ENGINE_MUSIC_SEQUENCER_H

#include "Atomic.h"
#include "SoundInstance.h"
#include "Vector.h"

namespace engine {

class MusicTrackPlayer;

// Starts the tracks of a set of music, and sounds together with them, at the
// right sample. The names are guesses
class MusicSequencer {
public:
    MusicSequencer();
    ~MusicSequencer();

    void Start(u64 time);
    void Pause(f32 time, u32 mask);
    void Resume(f32 time, u32 mask);
    bbool IsRunning() const;
    void AddTrack(MusicTrackPlayer* track, u64 time);
    void RemoveTrack(MusicTrackPlayer* track);
    void AddSound(BaseSoundInstance* sound, u64 time);
    void RemoveSound(BaseSoundInstance* sound);
    void Process();

    u64 GetTime() const { return m_time.Get(); }

private:
    struct Command {
        u32 m_type;
        MusicTrackPlayer* m_track;
        BaseSoundInstance* m_sound;
        u64 m_time;
    };

    AtomicQueue<Command> m_commands;
    Vector<Command> m_waiting;
    Publisher<u64> m_time;  // in samples
    u32 m_unk30;
    bool m_isPaused;
    u32 m_pauseMask;
    bool m_unk3C;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_SEQUENCER_H

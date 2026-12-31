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
    // What the thread of the sound has to do
    struct Command {
        enum Type {
            Type_None,
            Type_Start,
            Type_Pause,
            Type_Resume,
            Type_AddTrack,
            Type_AddSound,
            Type_RemoveTrack,
            Type_RemoveSound
        };

        Command() : m_type(Type_None), m_track(NULL), m_sound(NULL), m_time(0) {}

        Type m_type;
        MusicTrackPlayer* m_track;
        BaseSoundInstance* m_sound;
        u64 m_time;
    };

    // A track or a sound
    struct Entry {
        enum State {
            State_Waiting,
            State_Playing,
            State_Paused
        };

        Entry() { Clear(); }

        void Start();
        void Pause();
        void Clear()
        {
            m_time = 0;
            m_track = NULL;
            m_sound = NULL;
            m_state = State_Waiting;
        }
        bbool IsFree() const
        {
            bbool isFree = 0;
            if (!m_track && !m_sound)
                isFree = 1;
            return isFree;
        }

        u64 m_time;  // when it starts, in samples
        MusicTrackPlayer* m_track;
        BaseSoundInstance* m_sound;
        State m_state;
    };

    enum { c_maxEntries = 256 };

    // Called by the thread of the sound
    void ProcessAddTrack(MusicTrackPlayer* track, u64 time);
    void ProcessAddSound(BaseSoundInstance* sound, u64 time);
    void ProcessRemoveTrack(MusicTrackPlayer* track) NEVER_INLINE;
    void ProcessRemoveSound(BaseSoundInstance* sound);
    void ProcessPause();
    void ProcessResume();
    void ProcessStart(u64 time);
    void RemoveEntry(u32 i);

    AtomicQueue<Command> m_commands;
    Vector<Entry> m_entries;
    Publisher<u64> m_time;  // in samples
    u32 m_count;            // of the entries
    bool m_isPaused;
    u32 m_pauseMask;
    bool m_isRunning;  // the same for the thread of the sound
};

}  // namespace engine

#endif  // ENGINE_MUSIC_SEQUENCER_H

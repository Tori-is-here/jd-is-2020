#ifndef ENGINE_BRICK_H
#define ENGINE_BRICK_H

#include "Playable.h"

namespace engine {

// A part of a tape that plays something. The names are guesses
class Brick {
public:
    // Deletes the playable when it is deleted
    Brick(const PlayRange& range, u32 set, Playable* playable);
    ~Brick();

    void Update(const TapeTime& time);
    void Seek(const TapeTime& time);
    // Whether everything that has to be done for the time is done
    bbool IsReady(const TapeTime& time);
    bbool IsPlaying(SceneId scene);
    void Disable();
    String8 GetDescription() const;
    String8 GetName() const;
    bbool IsDone() const;

    enum State {
        State_Closed,
        State_Opening,
        State_Resetting,
        State_Ready,
        State_Playing,
        State_Closing,
        State_Seeking
    };

    const PlayRange& GetRange() const { return m_range; }
    Playable* GetPlayable() const { return m_playable; }
    State GetState() const { return m_state; }
    bool IsEnabled() const { return m_isEnabled; }
    // Whether it was open, and is closed now
    bbool WasPlayed() const { return m_openCount && m_state == State_Closed; }

private:
    Beat GetBeat(const TapeTime& time) const;
    // Whether it has to be open
    bbool IsNeeded(Beat beat) const;
    bbool IsInside(Beat beat) const;

    PlayRange m_range;
    Playable* m_playable;
    State m_state;
    u32 m_set;
    bool m_isEnabled;
    u32 m_openCount;
};

}  // namespace engine

#endif  // ENGINE_BRICK_H

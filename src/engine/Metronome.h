#ifndef ENGINE_METRONOME_H
#define ENGINE_METRONOME_H

#include "GameEvent.h"
#include "Vector.h"

namespace engine {

// Counts the bars of a song. Other objects use it to move with the music
class Metronome : public EventListener {
public:
    Metronome();
    virtual ~Metronome();
    virtual void ReceiveEvent(GameEvent* event);
    virtual String8 GetListenerName() { return "Metronome"; }

    void Reset();
    // The time signature has the beats of a bar, and the note that is a beat
    void SetTempo(u32 beatsPerMinute, u32 beatsPerBar, u32 beatUnit);
    void Update(f32 time);
    // Where it is in something that repeats, from 0 to 1. There are speed
    // repetitions in a bar
    f32 GetPosition(bbool isOffsetInBeats, f32 offset, f32 speed) const;

    void Start() { m_isRunning = 1; }
    void Stop() { m_isRunning = 0; }
    bbool IsRunning() const { return m_isRunning; }

    static const f32 c_animationOffset;  // in beats

private:
    f32 m_position;  // in the bar, from 0 to 1
    f32 m_time;      // since the start of the bar
    u32 m_barInGroup;
    u32 m_bar;
    u32 m_barsPerGroup;
    u32 m_beatsPerBar;
    u32 m_beatUnit;
    u32 m_beatsPerMinute;
    f32 m_unk24;
    f32 m_beatLength;
    f32 m_beatPart;  // how much of a bar a beat is
    bbool m_isRunning;
    f32 m_barLength;
    Vector<u32> m_unk38;
    Vector<u32> m_unk44;
};

}  // namespace engine

#endif  // ENGINE_METRONOME_H

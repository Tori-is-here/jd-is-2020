#ifndef ENGINE_MUSIC_TRACK_PLAYER_H
#define ENGINE_MUSIC_TRACK_PLAYER_H

#include "Atomic.h"
#include "MusicTrackData.h"
#include "MusicTrackStream.h"
#include "SoundBus.h"
#include "StreamVoice.h"
#include "MusicPosition.h"
#include "StringId.h"
#include "String8.h"
#include "TextureReference.h"

namespace engine {

class MusicSetPlayer;

// Plays one track of a set of music. The names are guesses
class MusicTrackPlayer {
public:
    enum State {
        State_None,
        State_Loading,
        State_Ready,
        State_Stopping
    };

    MusicTrackPlayer(MusicSetPlayer* set, u32 channels, StringId bus);
    virtual ~MusicTrackPlayer();
    virtual void Unk0C() {}

    void Open(const MusicTrackData* data, TapeBeat tapeStart, s64 offset, u64 startTime, Beat start, Beat end, u32 fadeInLength,
              Brick* brick, const String8& category);
    bbool IsReady() const;
    void Seek(Beat beat);
    void Stop();
    bbool IsDone();
    void Update(f32 seconds);
    bbool IsPlaying();
    // It isn't played after this beat of the tape
    void SetEnd(TapeBeat end);
    bbool EndsAt(TapeBeat beat) const;
    // In samples
    void FadeOut(u32 length, bbool isNow);
    s64 GetEndTime() const;
    f32 GetTime() const;
    bbool HasBeat(Beat beat);
    // In seconds
    f32 GetTime(Beat beat);
    f32 GetTrackTime(Beat beat);
    void SetPitch(f32 x);
    void GetPosition(MusicPosition& position, u64 time);
    void SetWaitingTime(u64 x);

    bbool IsActive() { return GetState() == State_Ready && m_playState != PlayState_None; }
    State GetState() const { return m_state; }
    bool IsStopped() const { return m_isStopped; }
    // Called by the thread of the sound
    void Start();
    void PauseVoice();
    void ResumeVoice();
    void SetPosition(u64 frame);
    // It doesn't play before the sequencer starts it
    void Synchronize(s32 x) { m_voice.Synchronize(x); }
    void StopSynchronizing() { m_voice.StopSynchronizing(); }
    void SetInSequencer(bbool x) { m_isInSequencer.Set(x); }

    // The beat of the tape when the track started
    f32 GetTapeOffset() const { return f32(m_tapeStart) - m_start.GetValue(); }

private:
    enum PlayState {
        PlayState_None,
        PlayState_Waiting,
        PlayState_Playing
    };

    struct Position {
        Position(u64 frame, f32 time) : m_frame(frame), m_time(time) {}
        Position(u64 frame) : m_frame(frame), m_time(GetSoundTime()) {}
        Position(const Position& x) : m_frame(x.m_frame), m_time(x.m_time) {}

        u64 m_frame;
        f32 m_time;
    };

    s32 GetTapeStart() const { return m_tapeStart; }
    s32 GetTapeEnd() const
    {
        f32 last = m_end.GetValue();
        f32 first = m_start.GetValue();
        return m_tapeStart + s32(last) - s32(first);
    }
    void SetState(State x);
    void SetPlayState(PlayState x);
    void AllocateVoice();
    void UpdateVolume();

    static u32 s_count;

    MusicTrackStream m_stream;
    Publisher<Position> m_position;
    const MusicTrackData* m_data;
    Brick* m_brick;
    s32 m_tapeStart;
    s64 m_offset;  // between the samples of the set and of the track
    Beat m_start;
    Beat m_end;
    // In samples
    s32 m_startSample;
    s32 m_endSample;
    s32 m_length;
    s32 m_fadeInLength;
    u32 m_fadeOutLength;
    s32 m_fadeOutEnd;
    f32 m_pitch;
    TextureReference m_file;
    u32 m_sampleRate;
    volatile State m_state;
    PlayState m_playState;
    bool m_isStarted;
    bool m_isStopped;
    bool m_isOpen;
    StringId m_busName;
    SoundBus m_bus;
    StreamVoice m_voice;
    bool m_isVoiceOpen;
    bool m_hasMemory;
    AtomicNumber m_isInSequencer;
    u64 m_waitingTime;  // when the set starts it, once it is ready
    MusicSetPlayer* m_set;
    bool m_unk68C;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_PLAYER_H

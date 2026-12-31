#ifndef ENGINE_MUSIC_TRACK_PLAYER_H
#define ENGINE_MUSIC_TRACK_PLAYER_H

#include "MusicTrackData.h"
#include "MusicPosition.h"
#include "StringId.h"
#include "String8.h"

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

    void Open(const MusicTrackData* data, TapeBeat tapeStart, s64 offset, u64 startTime, Beat start, Beat end, u32 fadeInLength,
              Brick* brick, const String8& category);
    bbool IsReady() const;
    void Seek(Beat beat);
    void Stop();
    bbool IsDone();
    void Update(f32 seconds);
    bbool IsPlaying() const;
    // It isn't played after this beat of the tape
    void SetEnd(TapeBeat end);
    bbool EndsAt(TapeBeat beat) const;
    // In samples
    void FadeOut(u32 length, bbool isNow);
    s64 GetEndTime() const;
    f32 GetTime() const;
    bbool HasBeat(Beat beat) const;
    // In seconds
    f32 GetTime(Beat beat) const;
    f32 GetTrackTime(Beat beat) const;
    void SetVolume(f32 x);
    void GetPosition(MusicPosition& position, u64 time) const;
    void SetWaitingTime(u64 x);

    State GetState() const { return m_state; }
    bool IsStopped() const { return m_isStopped; }
    // The beat of the tape when the track started
    f32 GetTapeOffset() const { return f32(m_tapeStart) - m_start.GetValue(); }

private:
    u8 m_unk4[0x174];
    s32 m_tapeStart;
    u8 m_unk17C[0xC];
    Beat m_start;
    u8 m_unk18C[0x28];
    State m_state;
    u8 m_unk1B8[5];
    bool m_isStopped;
    u8 m_unk1C0[0x4D0];
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_PLAYER_H

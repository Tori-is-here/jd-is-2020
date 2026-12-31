#ifndef ENGINE_MUSIC_SET_PLAYER_H
#define ENGINE_MUSIC_SET_PLAYER_H

#include "MusicPosition.h"
#include "MusicSequencer.h"
#include "SoundThread.h"
#include "String8.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class MusicTrackPlayer;
class SoundSetClipPlayer;

// Plays the tracks of a set of music one after the other. The names are guesses
class MusicSetPlayer : public SoundProcess {
public:
    MusicSetPlayer(const StringId& name, u32 index, const StringId& bus, u32 trackCount);
    virtual ~MusicSetPlayer();
    virtual void Process();

    void Update(f32 seconds);
    // Gives the number of the track
    u32 Open(const MusicTrackData* data, const TapeBeat& tapeStart, const Beat& start, const Beat& end, u32 isNow, Brick* brick, const String8& category,
             f32 fadeTime);
    bbool IsReady(u32 track) const;
    void Stop(u32 track);
    bbool IsDone(u32 track) const;
    void Remove(u32 track);
    void Reset();
    void Seek(const Beat& beat);
    // The masks tell who pauses it
    void Pause(f32 time, u32 mask);
    void Resume(f32 time, u32 mask);
    bbool IsPlaying() const;
    void End(TapeBeat beat, f32 fadeTime);
    // Starts a sound some samples before the end of the track, or at a beat
    bbool PlaySound(BaseSoundInstance* sound, u32 offset);
    bbool PlaySound(BaseSoundInstance* sound, Beat beat);
    void RemoveSound(BaseSoundInstance* sound);
    const MusicPosition& GetPosition() const;
    // In seconds
    f32 GetTime() const;
    f32 GetTime(Beat beat) const;
    void AddTrack(MusicTrackPlayer* track, u64 time);
    void Add(SoundSetClipPlayer* clip);
    void Remove(SoundSetClipPlayer* clip);
    void RemoveClip(Brick* brick);

private:
    typedef Vector<MusicTrackPlayer*> Tracks;

    enum SeekState {
        SeekState_None,
        SeekState_Waiting,
        SeekState_Loading
    };

    u32 FindFree() const;
    u32 FindPlaying() const;
    MusicTrackPlayer* FindTrack(TapeBeat end);
    void EndTracks(TapeBeat beat);
    void OnUpdated();

    u32 m_current;
    s32 m_playing;
    Tracks m_tracks;
    StringId m_name;
    StringId m_bus;
    u32 m_trackCount;
    f32 m_volume;
    MusicSequencer m_sequencer;
    u32 m_unk68;
    u32 m_unk6C;
    s32 m_unk70;
    u32 m_unk74;
    s32 m_unk78;
    MusicPosition m_position;
    SeekState m_seekState;
    Beat m_seekBeat;
    u32 m_index;
    Vector<SoundSetClipPlayer*> m_clips;
    u32 m_unkA0;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_SET_PLAYER_H

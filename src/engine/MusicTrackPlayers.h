#ifndef ENGINE_MUSIC_TRACK_PLAYERS_H
#define ENGINE_MUSIC_TRACK_PLAYERS_H

#include "Engine.h"
#include "MusicPosition.h"
#include "MusicSetPlayer.h"
#include "MusicTrackStarts.h"

namespace engine {

// Plays the music of songs. The names are guesses
class MusicTrackPlayers {
public:
    MusicTrackPlayers(const SoundConfig_Template* config);
    virtual ~MusicTrackPlayers();
    virtual void Update(f32 seconds);

    void Init();
    // Returns the number of the sound
    u32 Open(u32 set, const MusicTrackData* data, TapeBeat tapeStart, Beat start, Beat end, u32 unk,
             Brick* brick, const String8& category, f32 unk2);
    u32 IsReady(u32 sound);
    void Stop(u32 sound);
    bbool IsDone(u32 sound);
    // The others are for all sounds of a set
    void Reset(u32 set);
    void Seek(u32 set, Beat beat);
    void End(u32 set, TapeBeat beat, f32 fadeTime);
    void StartSet(u32 set);
    void PauseSet(u32 set);
    bbool IsSetPlaying(u32 set);
    const MusicPosition& GetPosition(u32 set) const;
    const MusicPosition& GetCurrentPosition() const;
    // In seconds
    f32 GetTime(u32 set) const;
    f32 GetTime(u32 set, Beat beat) const;
    f32 GetTime(u32 set, TapeBeat beat) const;
    // Starts a sound some samples before the end of the track, or at a beat
    bbool PlaySound(BaseSoundInstance* sound, u32 set, u32 offset);
    bbool PlaySound(BaseSoundInstance* sound, u32 set, Beat beat);
    void RemoveSound(BaseSoundInstance* sound);
    void Remove(u32 sound);
    // Stops the sounds of a clip
    void RemoveClip(Brick* brick);
    // Clips that have to know the beat of the set
    void Add(u32 set, SoundSetClipPlayer* clip);
    void Remove(u32 set, SoundSetClipPlayer* clip);
    MusicTrackStarts& GetStarts() { return m_starts; }

private:
    MusicTrackStarts m_starts;
    Vector<MusicSetPlayer*> m_sets;
    u32 m_trackCount;  // of a set
    u32 m_currentSet;
    u32 m_unk74;
    u32 m_unk78;
    TextureReference m_unk7C;
    TextureReference m_unk80;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_PLAYERS_H

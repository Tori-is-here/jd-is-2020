#ifndef ENGINE_PLAYABLE_H
#define ENGINE_PLAYABLE_H

#include "Beat.h"
#include "SceneData.h"
#include "String8.h"

namespace engine {

// The names in this file are guesses

class PlayableClip;

// A beat of a tape, which has the clips that are played one after another
class TapeBeat {
public:
    TapeBeat(s32 x) : m_value(x) {}
    TapeBeat(const TapeBeat& x) : m_value(x.m_value) {}

    TapeBeat operator-(const TapeBeat& x) const { return TapeBeat(m_value - x.m_value); }
    s32 GetValue() const { return m_value; }

private:
    s32 m_value;
};

// Where a tape is in the music
struct TapeTime {
    TapeBeat m_musicStart;  // the beat of the tape where the music starts
    Beat m_beat;  // of the music
};

// When something is played, in beats
struct PlayRange {
    TapeBeat m_tapeStart;
    s32 m_start;  // in the music
    s32 m_length;
    s32 m_preload;  // how long before the start it is opened
    bool m_once;

    Beat GetStart() const { return Beat(m_start); }
    Beat GetEnd() const { return GetStart() + GetLength(); }
    Beat GetLength() const { return Beat(m_length); }
    Beat GetPreload() const { return Beat(m_preload); }
};

// Something that a clip can play, such as music or a video
class Playable {
public:
    virtual ~Playable() {}
    virtual void Open(const PlayRange& range, u32 set, PlayableClip* clip) {}
    virtual void Seek(Beat beat) {}
    virtual bbool IsSeekDone() { return 1; }
    virtual bbool IsReady() { return 1; }
    // Whether it has to be closed before it can be opened again
    virtual bbool NeedsReset() { return 0; }
    virtual void Reset() {}
    virtual bbool IsReset() { return 1; }
    virtual void Close() {}
    virtual bbool IsClosed() { return 1; }
    virtual void Start() {}
    virtual void Stop() {}
    virtual void Update(Beat beat) {}
    virtual bbool IsPlaying(SceneId scene) { return 0; }
    virtual String8 GetName() { return "Unnamed"; }
    // What is played, for the people that make the game
    virtual String8 GetDescription(const PlayRange& range) { return "Unknown"; }
};

}  // namespace engine

#endif  // ENGINE_PLAYABLE_H

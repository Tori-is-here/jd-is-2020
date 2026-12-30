#ifndef ENGINE_PLAYABLE_H
#define ENGINE_PLAYABLE_H

#include "Beat.h"
#include "SceneData.h"
#include "String8.h"

namespace engine {

// The names in this file are guesses

// When something is played, in beats
struct PlayRange {
    StringId m_part;
    s32 m_start;
    s32 m_length;
};

// Something that a clip can play, such as music or a video
class Playable {
public:
    virtual ~Playable() {}
    virtual void Open(const PlayRange& range, u32 set, u32 unk) {}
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

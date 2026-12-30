#ifndef ENGINE_PLEO_PLAYABLE_H
#define ENGINE_PLEO_PLAYABLE_H

#include "Playable.h"
#include "VideoPlayer.h"

namespace engine {

class EventSender;

// Plays the video of a scene in time with its music. The name is a guess
class PleoPlayable : public Playable {
public:
    PleoPlayable();
    virtual ~PleoPlayable();

    virtual void Open(const PlayRange& range, u32 set, PlayableClip* clip);
    virtual void Seek(Beat beat);
    virtual bbool IsSeekDone();
    virtual bbool IsReady();
    virtual bbool NeedsReset() { return 1; }
    virtual void Reset();
    virtual bbool IsReset() { return IsClosed(); }
    virtual void Close();
    virtual bbool IsClosed();
    virtual void Start();
    virtual void Stop();
    virtual void Update(Beat beat);
    virtual bbool IsPlaying(SceneId scene) { return scene == m_scene; }
    virtual String8 GetName() { return "Pleo"; }
    virtual String8 GetDescription(const PlayRange& range);

private:
    void Prepare(const VideoInfo& source) NEVER_INLINE;
    f64 GetTime(Beat beat);
    void SendEvents();

    // These are used instead of those of the scene, unless they are empty
    Path m_path;
    VideoName m_url;
    String8 m_channel;
    SceneId m_scene;
    bbool m_isRelative;
    Beat m_start;
    VideoClock* m_clock;
    VideoPlayer m_player;
    EventSender* m_sender;
    bbool m_hasSentError;
    bbool m_isStarving;
};

}  // namespace engine

#endif  // ENGINE_PLEO_PLAYABLE_H

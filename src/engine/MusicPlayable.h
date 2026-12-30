#ifndef ENGINE_MUSIC_PLAYABLE_H
#define ENGINE_MUSIC_PLAYABLE_H

#include "Playable.h"

namespace engine {

// Plays the music of a scene's song. The name is a guess
class MusicPlayable : public Playable {
public:
    MusicPlayable();
    virtual ~MusicPlayable();

    void SetScene(SceneId scene);

    virtual void Open(const PlayRange& range, u32 set, PlayableClip* clip);
    virtual bbool IsSeekDone();
    virtual bbool IsReady();
    virtual void Close();
    virtual bbool IsClosed();
    virtual void Update(Beat beat);
    virtual bbool IsPlaying(SceneId scene)
    {
        bbool isPlaying = 0;
        if (m_scene == scene && m_isOpen)
            isPlaying = 1;
        return isPlaying;
    }
    virtual String8 GetName() { return "MusicTrack"; }
    virtual String8 GetDescription(const PlayRange& range);

private:
    SceneId m_scene;
    String8 m_category;
    u32 m_sound;
    bool m_isOpen;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_PLAYABLE_H

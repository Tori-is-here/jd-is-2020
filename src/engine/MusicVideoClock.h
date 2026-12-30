#ifndef ENGINE_MUSIC_VIDEO_CLOCK_H
#define ENGINE_MUSIC_VIDEO_CLOCK_H

#include "SceneData.h"
#include "VideoPlayer.h"

namespace engine {

// Follows the music of a scene. The name is a guess
class MusicVideoClock : public VideoClock {
public:
    MusicVideoClock(SceneDataManager* data, SceneId scene, bbool isRelative, Beat start);

    virtual ~MusicVideoClock() {}
    virtual f64 GetTime() const;
    virtual void Reset(Beat beat);
    virtual void Update(Beat beat);

private:
    f64 m_time;
    SceneDataManager* m_data;
    SceneId m_scene;
    bbool m_isRelative;
    Beat m_start;  // the beat that the time is relative to
};

}  // namespace engine

#endif  // ENGINE_MUSIC_VIDEO_CLOCK_H

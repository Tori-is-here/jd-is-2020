#ifndef ENGINE_BRICK_PLAYER_H
#define ENGINE_BRICK_PLAYER_H

#include "Brick.h"
#include "Vector.h"

namespace engine {

// Plays the bricks of a tape one after another. The names are guesses
class BrickPlayer {
public:
    BrickPlayer(u32 set);
    ~BrickPlayer();

    void Update();
    void RemovePlayables(const Vector<Playable*>& playables);
    bbool IsReady();
    void Start();
    void Pause();
    bbool IsStarted() const;
    void Reset();
    const TapeTime& GetTime() const;
    void Resume();
    void Suspend();
    void Seek(Beat beat);
    // Whether something of the scene is played, or everything if all is set
    bbool IsPlaying(SceneId scene, bbool all);
    void Stop(SceneId scene);
    bbool HasBricks() const;

    bool IsSystemPaused() const { return m_isSuspended; }

private:
    void SetPaused(bool isPaused, bool isSuspended, bool isSeekPaused);

    u32 m_set;
    // It only plays if all of them are false
    bool m_isPaused;
    bool m_isSuspended;
    bool m_isSeekPaused;
    Vector<Brick*> m_bricks;
    TapeTime m_time;
    TapeTime m_seekTime;
    bool m_isSeeking;
    bool m_isWaiting;  // until the music is at the new time
};

}  // namespace engine

#endif  // ENGINE_BRICK_PLAYER_H

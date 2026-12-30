#ifndef ENGINE_SCENE_CHANNEL_H
#define ENGINE_SCENE_CHANNEL_H

#include "Beat.h"
#include "SceneData.h"

namespace engine {

class Brick;

// Shows a scene in one of its channels, and can play bricks there. A scene has
// one provider for each channel. The name of the class was found with its
// event, EventBrickProvider, the others are guesses
class BrickProvider {
public:
    virtual ~BrickProvider() {}
    // Returns a number for the other functions
    virtual u32 OpenBrick(u32 set, SceneId scene, u32 channel, TapeBeat start, TapeBeat length, Brick* brick) = 0;
    virtual bbool IsBrickReady(u32 id) { return 0; }
    virtual void SeekBrick(u32 id, Beat beat) {}
    virtual bbool IsBrickSeekDone(u32 id) { return 0; }
    virtual void CloseBrick(u32 id) {}
    virtual bbool IsBrickClosed(u32 id) { return 0; }
    virtual void StartBrick(u32 id) {}
    virtual void StopBrick(u32 id) {}
    virtual void UpdateBrick(u32 id, Beat beat) {}
};

enum SceneChannel {
    SceneChannel_Main = 0x2,
    SceneChannel_Preview0 = 0x800,
    SceneChannel_Preview1 = 0x1000,
    SceneChannel_Preview2 = 0x2000,
    SceneChannel_Preview3 = 0x4000,
    SceneChannel_Player0 = 0x8000,
    SceneChannel_Player1 = 0x10000,
    SceneChannel_Player2 = 0x20000,
    SceneChannel_Player3 = 0x40000
};

}  // namespace engine

#endif  // ENGINE_SCENE_CHANNEL_H

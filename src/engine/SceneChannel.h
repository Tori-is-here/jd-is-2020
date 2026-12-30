#ifndef ENGINE_SCENE_CHANNEL_H
#define ENGINE_SCENE_CHANNEL_H

#include "EngineTypes.h"

namespace engine {

// Something that shows a scene in one of its channels. A scene has one user for
// each channel. The names in this file are guesses
class SceneChannelUser {
public:
    virtual ~SceneChannelUser() {}
    virtual bbool Unk0C() = 0;
    virtual bbool Unk10() { return 0; }
    virtual void Unk14() {}
    virtual bbool Unk18() { return 0; }
    virtual void Unk1C() {}
    virtual bbool Unk20() { return 0; }
    virtual void AddUser() {}
    virtual void RemoveUser() {}
    virtual void Unk2C() {}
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

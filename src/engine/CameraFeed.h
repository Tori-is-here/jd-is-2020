#ifndef ENGINE_CAMERA_FEED_H
#define ENGINE_CAMERA_FEED_H

#include "TextureReference.h"

namespace engine {

// Something that shows what the player's camera sees. The class's name is a
// guess
class CameraFeedUser {
public:
    virtual ~CameraFeedUser() {}
    virtual const char* GetName() = 0;
};

// Gives the picture of the player's camera while something uses it. The
// class's name is a guess
class CameraFeed {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual const TextureReference& GetTexture() = 0;
    virtual void Start() = 0;
    virtual void Stop() = 0;

    void AddUser(CameraFeedUser* user);
    void RemoveUser(CameraFeedUser* user);

private:
    u32 m_userCount;
};

}  // namespace engine

#endif  // ENGINE_CAMERA_FEED_H

#ifndef ENGINE_CAMERA_CONTROLLER_H
#define ENGINE_CAMERA_CONTROLLER_H

#include "Vec.h"

namespace engine {

class Actor;
class GameEvent;

// Where a camera is and how it sees
struct CameraView {
    Vec3 m_position;
    Vec3 m_direction;
    Vec3 m_up;
    f32 m_fieldOfView;
    f32 m_unk28;  // a fixed camera gives its distance
    f32 m_unk2C;
    u32 m_unk30;
    Vec3 m_unk34;
};

// Something that can move the camera
class CameraController {
public:
    virtual ~CameraController() {}

    virtual void GetView(CameraView& view) = 0;
    virtual void Unk10() {}
    virtual Actor* GetActor() const { return NULL; }
    virtual void Send(GameEvent* event) {}
    virtual void Unk1C() {}
    virtual bbool Unk20() { return 0; }
    virtual bbool Unk24() { return 0; }
};

// Moves a camera as its controllers say. A new one takes over little by little
class CameraControllerManager {
public:
    enum Camera {
        Camera_Main = 1,
        Camera_Remote = 2,
        Camera_Both = Camera_Main | Camera_Remote
    };

    // The manager of a camera, if there is one
    static CameraControllerManager* Get(u32 camera);
    // Moves the cameras to a place at once
    static void Teleport(u32 cameras, const Vec3& position);

    void Add(CameraController* controller);
    void Remove(CameraController* controller);
    // The times are in seconds
    void Activate(CameraController* controller, f32 time);
    void Deactivate(CameraController* controller, f32 time);
};

}  // namespace engine

#endif  // ENGINE_CAMERA_CONTROLLER_H

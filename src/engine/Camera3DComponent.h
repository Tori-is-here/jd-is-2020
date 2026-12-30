#ifndef ENGINE_CAMERA_3D_COMPONENT_H
#define ENGINE_CAMERA_3D_COMPONENT_H

#include "ActorComponent.h"
#include "CameraController.h"

namespace engine {

class Camera3DComponent_Template;
class Mesh3DComponent;

// Moves the camera with a node of the actor's model, while an event has
// turned it on
class Camera3DComponent : public ActorComponent, public CameraController {
public:
    static const u32 c_id = 0x90296FE0;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    Camera3DComponent()
        : m_cameras(CameraControllerManager::Camera_Both),
          m_startTime(0.05f),
          m_stopTime(0.05f),
          m_unk20(13.0f),
          m_manager(NULL),
          m_remoteManager(NULL),
          m_mesh(NULL),
          m_node(-1),
          m_isActive(0),
          m_position(Vec3::c_zero),
          m_direction(-Vec3::c_zAxis),
          m_up(Vec3::c_yAxis),
          m_lastPosition(Vec3::c_zero)
    {
    }
    virtual ~Camera3DComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Camera3DComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Stop();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk90();
    virtual void GetView(CameraView& view);
    virtual Actor* GetActor() const { return m_actor; }

private:
    const Camera3DComponent_Template* GetTemplate() const;
    void SetActive(bbool x);

    u32 m_cameras;  // CameraControllerManager::Camera
    f32 m_startTime;
    f32 m_stopTime;
    f32 m_unk20;
    CameraControllerManager* m_manager;
    CameraControllerManager* m_remoteManager;
    Mesh3DComponent* m_mesh;
    s32 m_node;
    bbool m_isActive;
    Vec3 m_position;
    Vec3 m_direction;
    Vec3 m_up;
    Vec3 m_lastPosition;
};

class Camera3DComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x64C53B66;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    virtual ~Camera3DComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Camera3DComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) Camera3DComponent; }
    virtual u32 GetComponentId() const { return Camera3DComponent::c_id; }

    const StringId& GetNode() const { return m_node; }

private:
    StringId m_node;
};

inline const Camera3DComponent_Template* Camera3DComponent::GetTemplate() const
{
    return static_cast<const Camera3DComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_CAMERA_3D_COMPONENT_H

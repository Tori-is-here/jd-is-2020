#ifndef ENGINE_BASE_CAMERA_COMPONENT_H
#define ENGINE_BASE_CAMERA_COMPONENT_H

#include "ActorComponent.h"
#include "CameraController.h"

namespace engine {

class BaseCameraComponent_Template;

// Moves the camera
class BaseCameraComponent : public ActorComponent, public CameraController {
public:
    static const u32 c_id = 0x71405453;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    BaseCameraComponent();
    virtual ~BaseCameraComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 0; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Activate();
    virtual void Deactivate();
    virtual void Start();
    virtual void Stop();
    virtual Actor* GetActor() const { return m_actor; }

    void SetEnabled(bbool x);

protected:
    const BaseCameraComponent_Template* GetTemplate() const;

    CameraControllerManager* m_manager;
    bbool m_isRemote;
};

class BaseCameraComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x680B2173;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    BaseCameraComponent_Template();
    virtual ~BaseCameraComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    bbool StartsEnabled() const { return m_startsEnabled; }
    f32 GetTime() const { return m_time; }

protected:
    bbool m_startsEnabled;
    f32 m_time;  // until it has taken over
};

inline const BaseCameraComponent_Template* BaseCameraComponent::GetTemplate() const
{
    return static_cast<const BaseCameraComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_BASE_CAMERA_COMPONENT_H

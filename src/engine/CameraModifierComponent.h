#ifndef ENGINE_CAMERA_MODIFIER_COMPONENT_H
#define ENGINE_CAMERA_MODIFIER_COMPONENT_H

#include "Aabb.h"
#include "ActorComponent.h"

namespace engine {

// Changes how the camera moves while it is in an area
class CameraModifierComponent : public ActorComponent {
public:
    static const s32 c_minPriority = -0x7FFFFFFF - 1;

    // What the camera is allowed to show
    Aabb GetLimits() const;
    // Where the camera has to be
    Aabb GetArea() const;
    void ResetArea();

    Actor* GetActor() const { return m_actor; }
    f32 GetFieldOfView() const { return m_fieldOfView; }
    f32 GetDistance() const { return m_distance; }
    const Vec2& GetUnk58() const { return m_unk58; }
    s32 GetPriority() const { return m_priority; }
    bbool IsEverywhere() const { return m_isEverywhere; }
    bbool HasLeftLimit() const { return m_limitsLeft; }
    bbool HasRightLimit() const { return m_limitsRight; }
    bbool HasTopLimit() const { return m_limitsTop; }
    bbool HasBottomLimit() const { return m_limitsBottom; }
    bbool HasLimits() const { return m_limitsLeft || m_limitsRight || m_limitsTop || m_limitsBottom; }

private:
    u8 m_unk10[0x20];
    f32 m_fieldOfView;
    u8 m_unk34[0x14];
    f32 m_distance;
    u8 m_unk4C[0xC];
    Vec2 m_unk58;
    u8 m_unk60[0x70];
    s32 m_priority;
    bool m_limitsLeft;
    bool m_limitsRight;
    bool m_limitsTop;
    bool m_limitsBottom;
    u8 m_unkD8[0x164];
    bbool m_isEverywhere;
    u8 m_unk240[0x10];
};

}  // namespace engine

#endif  // ENGINE_CAMERA_MODIFIER_COMPONENT_H

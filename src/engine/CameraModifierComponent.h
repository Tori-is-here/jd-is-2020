#ifndef ENGINE_CAMERA_MODIFIER_COMPONENT_H
#define ENGINE_CAMERA_MODIFIER_COMPONENT_H

#include "Aabb.h"
#include "Actor.h"
#include "ActorComponent.h"
#include "CameraModifier.h"
#include "CurveParams.h"

namespace engine {

class CameraModifierComponent_Template;

// Changes how the camera moves while it is in an area
class CameraModifierComponent : public ActorComponent {
public:
    static const u32 c_id = 0x6C8DD66E;
    static const s32 c_minPriority = -0x7FFFFFFF - 1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    CameraModifierComponent();
    virtual ~CameraModifierComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraModifierComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Activate();
    virtual void Deactivate();
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Stop();
    virtual void OnDepthChanged(f32 depth, f32 position) { UpdatePlace(); }
    virtual void OnScaleChanged(const Vec2& scale, const Vec2& old) { UpdatePlace(); }
    virtual void Unk74() { UpdatePlace(); }
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk98() { UpdatePlace(); }

    // What the camera is allowed to show
    Aabb GetLimits() const;
    // Where the camera has to be
    Aabb GetArea() const;
    void ResetArea();

    Actor* GetActor() const { return m_actor; }
    f32 GetFieldOfView() const { return m_values.m_fieldOfView; }
    f32 GetDistance() const { return m_values.m_offset.m_z; }
    const Vec2& GetUnk58() const { return m_values.m_direction; }
    s32 GetPriority() const { return m_settings.m_priority; }
    bbool IsEverywhere() const { return m_isEverywhere; }
    bbool HasLeftLimit() const { return m_settings.m_limitsLeft; }
    bbool HasRightLimit() const { return m_settings.m_limitsRight; }
    bbool HasTopLimit() const { return m_settings.m_limitsTop; }
    bbool HasBottomLimit() const { return m_settings.m_limitsBottom; }
    bbool HasLimits() const
    {
        return m_settings.m_limitsLeft || m_settings.m_limitsRight || m_settings.m_limitsTop || m_settings.m_limitsBottom;
    }

private:
    // Goes over one side of the area and comes back after a while
    struct SideState {
        enum Phase { Phase_None, Phase_In, Phase_Out, Phase_Wait };

        SideState() : m_progress(0.0f), m_speed(0.0f), m_phase(Phase_None), m_start(0.0f), m_startSpeed(0.0f) {}

        void Reset()
        {
            m_progress = 0.0f;
            m_phase = Phase_None;
            m_start = 0.0f;
        }

        // A negative time goes back
        void SetDuration(f32 x)
        {
            if (x)
                m_speed = 1.0f / x;
            else
                m_speed = FLT_MAX * Select(x, 1.0f, -1.0f);
        }

        f32 m_progress;  // of the phase, from 0 to 1
        f32 m_speed;
        s32 m_phase;
        f32 m_start;
        f32 m_startSpeed;
    };

    // Where the change starts or ends little by little
    struct Blend {
        Blend() : m_position(0.0f), m_scale(0.0f) {}

        void Set(f32 size, f32 position)
        {
            m_scale = 1.0f / size;
            m_position = position;
        }

        f32 m_position;
        f32 m_scale;  // 1 / size, or 0 without a blend
    };

    const CameraModifierComponent_Template* GetTemplate() const;
    void Register();
    void Unregister();
    void UpdatePlace();
    void UpdateAxes();
    void UpdateBlends();
    void ClampBlends(f32 size);
    void ClampBlendsToWidth() { ClampBlends(m_actor->GetFlatBounds().GetWidth()); }
    void ClampBlendsToHeight() { ClampBlends(m_actor->GetFlatBounds().GetHeight()); }
    void ClampSides();
    void ClampSide(CameraModifier::Side& side);
    void UpdateSide(f32 time, const CameraModifier::Side& side, SideState& state, f32& offset, f32& unk);
    void UpdateBounds()
    {
        Aabb bounds(m_area);
        bounds.Stretch(m_actor->GetScale());
        bounds.Move(m_actor->GetPosition2());
        m_actor->SetBounds(bounds);
    }

    static f32 s_minUnkCX;
    static f32 s_minUnkCY;
    static f32 s_minStart;
    static f32 s_minProgress;
    static f32 s_maxProgress;

    bbool m_isActive;
    Aabb m_area;  // relative to the actor
    u32 m_unk24;
    CameraModifierValues m_values;
    CameraModifier m_settings;
    SideState m_left;
    SideState m_right;
    SideState m_top;
    SideState m_bottom;
    Vec3 m_lastPosition;
    Vec2 m_minOffset;
    Vec2 m_maxOffset;
    Vec2 m_unk1C0;
    Vec2 m_unk1C8;
    LogisticParams m_curve;
    bbool m_hasBlends;
    Blend m_leftBlend;
    Blend m_rightBlend;
    Blend m_topBlend;
    Blend m_bottomBlend;
    u32 m_cameras;  // CameraControllerManager::Camera
    bbool m_isEverywhere;
    bbool m_isRegistered;
    u32 m_unk244;
    Vec2 m_unk248;
};

class CameraModifierComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0xDCA22B54;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    CameraModifierComponent_Template();
    virtual ~CameraModifierComponent_Template() {}

    static CameraModifierComponent_Template* New() NEVER_INLINE;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) CameraModifierComponent; }
    virtual u32 GetComponentId() const { return CameraModifierComponent::c_id; }

    const CameraModifier_Template& GetModifier() const { return m_modifier; }
    const Vec2& GetScale() const { return m_scale; }

private:
    CameraModifier_Template m_modifier;
    Vec2 m_scale;  // of an actor that has none
};

inline const CameraModifierComponent_Template* CameraModifierComponent::GetTemplate() const
{
    return static_cast<const CameraModifierComponent_Template*>(m_template);
}

inline CameraModifierComponent_Template* CameraModifierComponent_Template::New()
{
    return new (MemoryId_Serializer) CameraModifierComponent_Template;
}

}  // namespace engine

#endif  // ENGINE_CAMERA_MODIFIER_COMPONENT_H

#include "CameraModifierComponent.h"

#include "CameraController.h"

namespace engine {

f32 CameraModifierComponent::s_minUnkCX = 0.0f;
f32 CameraModifierComponent::s_minUnkCY = 0.0f;
f32 CameraModifierComponent::s_minStart = 0.0f;
f32 CameraModifierComponent::s_minProgress = 0.0f;
f32 CameraModifierComponent::s_maxProgress = 1.0f;

void CameraModifierComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraModifierComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    bbool isLoading = flags & 1;
    if (isLoading && !(serializer.m_flags & Serializer::Flag_Unk4))
        CameraModifierComponent::Deactivate();
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeU32(NULL, m_cameras);
        serializer.SerializeS32(NULL, m_isEverywhere);
        SerializeMember(serializer, m_settings, flags);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_UnkC0))
        SerializeMember(serializer, m_area, flags);
    serializer.EndCondition();
    if (isLoading && !(serializer.m_flags & Serializer::Flag_Unk4))
        Register();
}

void CameraModifierComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraModifierComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_modifier, flags);
    serializer.SerializeVec2(NULL, m_scale);
}

CameraModifierComponent_Template::CameraModifierComponent_Template() : m_scale(32.4f, 18.225f) {}

CameraModifierComponent::CameraModifierComponent()
    : m_isActive(1), m_area(Vec2::c_zero, Vec2::c_zero), m_unk24(0), m_lastPosition(Vec3::c_zero), m_minOffset(Vec2::c_zero), m_maxOffset(Vec2::c_zero),
      m_unk1C0(Vec2::c_zero), m_unk1C8(Vec2::c_zero), m_hasBlends(0), m_cameras(CameraControllerManager::Camera_Both),
      m_isEverywhere(0), m_isRegistered(0), m_unk244(0), m_unk248(Vec2::c_zero)
{
    m_curve.m_maxInput = 10.0f;
    m_curve.m_minInput = -10.0f;
}

void CameraModifierComponent::Load(u32 mode)
{
    m_actor->AddListener(EventPause::c_id, this);
    m_actor->AddListener(EventTrigger::c_id, this);
    m_values.Init(&m_settings, &GetTemplate()->GetModifier());
    if (1.0f == m_actor->GetScale().m_x && 1.0f == m_actor->GetScale().m_y)
    {
        m_actor->SetInitialSceneScale(GetTemplate()->GetScale(), 1, NULL);
        m_actor->SetScale(GetTemplate()->GetScale());
    }
    if (m_area.IsEmpty())
        m_area.SetSize(Vec2(0.5f, 0.5f));
    UpdatePlace();
}

void CameraModifierComponent::Deactivate() { Unregister(); }

void CameraModifierComponent::Stop() { Unregister(); }

void CameraModifierComponent::Start() { m_lastPosition = m_actor->GetPosition(); }

void CameraModifierComponent::Activate()
{
    if (!m_actor->GetTemplate()->IsHidden())
        Register();
}

void CameraModifierComponent::ReceiveEvent(GameEvent* event)
{
    if (EventPause* pause = DynamicCast<EventPause>(event, EventPause::c_id))
    {
        if (pause->IsPaused())
        {
            m_isActive = 0;
            Unregister();
        }
        else
        {
            m_isActive = 1;
            Register();
        }
    }
    else if (EventTrigger* trigger = DynamicCast<EventTrigger>(event, EventTrigger::c_id))
    {
        if (trigger->IsStart())
        {
            m_isActive = 1;
            Register();
        }
        else
        {
            m_isActive = 0;
            Unregister();
        }
    }
}

inline void CameraModifierComponent::UpdatePlace()
{
    UpdateBounds();
    f32& sin = m_values.m_direction.m_y;
    f32& cos = m_values.m_direction.m_x;
    SinCos(cos, sin, m_actor->GetAngle());
    if (m_actor->IsFlipped())
        m_values.m_direction = m_values.m_direction * -1.0f;
    UpdateBlends();
    ClampSides();
    UpdateAxes();
    m_settings.m_unkC.m_x = Max(s_minUnkCX, m_settings.m_unkC.m_x);
    m_settings.m_unkC.m_y = Max(s_minUnkCY, m_settings.m_unkC.m_y);
    m_unk248 = m_settings.m_unkC;
}

void CameraModifierComponent::UpdateAxes()
{
    m_values.m_isVertical = 0;
    m_values.m_isHorizontal = 0;
    if (GetTemplate()->GetModifier().m_isFree)
    {
        m_values.m_isVertical = 1;
        m_values.m_isHorizontal = 1;
    }
    else if (GetTemplate()->GetModifier().m_isVertical)
    {
        if (AbsSingle(m_values.m_direction.m_y) >= 0.70710677f)
            m_values.m_isVertical = 1;
        else
            m_values.m_isHorizontal = 1;
    }
}

inline void CameraModifierComponent::ClampBlends(f32 size)
{
    if (m_settings.m_startBlend && m_settings.m_endBlend)
    {
        f32 rest = m_settings.m_startBlend + m_settings.m_endBlend - size;
        if (rest > 0.0f)
        {
            m_settings.m_startBlend = m_settings.m_startBlend - 0.5f * rest;
            m_settings.m_endBlend = m_settings.m_endBlend - 0.5f * rest;
        }
    }
    else
    {
        m_settings.m_startBlend = Min(m_settings.m_startBlend, size);
        m_settings.m_endBlend = Min(m_settings.m_endBlend, size);
    }
}

void CameraModifierComponent::UpdateBlends()
{
    m_leftBlend.m_scale = 0.0f;
    m_rightBlend.m_scale = 0.0f;
    m_topBlend.m_scale = 0.0f;
    m_bottomBlend.m_scale = 0.0f;
    m_settings.m_startBlend = AbsSingle(m_settings.m_startBlend);
    m_settings.m_endBlend = AbsSingle(m_settings.m_endBlend);
    if (m_values.m_direction.m_y <= -0.70710677f)
    {
        ClampBlendsToHeight();
        if (m_settings.m_startBlend)
        {
            m_topBlend.Set(m_settings.m_startBlend, m_actor->GetFlatBounds().GetMax().m_y - m_settings.m_startBlend);
        }
        if (m_settings.m_endBlend)
        {
            m_bottomBlend.Set(m_settings.m_endBlend, m_settings.m_endBlend + m_actor->GetFlatBounds().GetMin().m_y);
        }
    }
    else if (m_values.m_direction.m_y >= 0.70710677f)
    {
        ClampBlendsToHeight();
        if (m_settings.m_startBlend)
        {
            m_bottomBlend.Set(m_settings.m_startBlend, m_settings.m_startBlend + m_actor->GetFlatBounds().GetMin().m_y);
        }
        if (m_settings.m_endBlend)
        {
            m_topBlend.Set(m_settings.m_endBlend, m_actor->GetFlatBounds().GetMax().m_y - m_settings.m_endBlend);
        }
    }
    else if (m_values.m_direction.m_x >= 0.70710677f)
    {
        ClampBlendsToWidth();
        if (m_settings.m_startBlend)
        {
            m_leftBlend.Set(m_settings.m_startBlend, m_settings.m_startBlend + m_actor->GetFlatBounds().GetMin().m_x);
        }
        if (m_settings.m_endBlend)
        {
            m_rightBlend.Set(m_settings.m_endBlend, m_actor->GetFlatBounds().GetMax().m_x - m_settings.m_endBlend);
        }
    }
    else
    {
        ClampBlendsToWidth();
        if (m_settings.m_startBlend)
        {
            m_rightBlend.Set(m_settings.m_startBlend, m_actor->GetFlatBounds().GetMax().m_x - m_settings.m_startBlend);
        }
        if (m_settings.m_endBlend)
        {
            m_leftBlend.Set(m_settings.m_endBlend, m_settings.m_endBlend + m_actor->GetFlatBounds().GetMin().m_x);
        }
    }
    m_hasBlends = m_topBlend.m_scale > 0.0f || m_bottomBlend.m_scale > 0.0f || m_rightBlend.m_scale > 0.0f || m_leftBlend.m_scale > 0.0f;
}

void CameraModifierComponent::ClampSides()
{
    if (m_settings.m_limitsLeft)
        ClampSide(m_settings.m_left);
    else
        m_settings.m_left.m_distance = 0.0f;
    if (m_settings.m_limitsRight)
        ClampSide(m_settings.m_right);
    else
        m_settings.m_right.m_distance = 0.0f;
    if (m_settings.m_limitsTop)
        ClampSide(m_settings.m_top);
    else
        m_settings.m_top.m_distance = 0.0f;
    if (m_settings.m_limitsBottom)
        ClampSide(m_settings.m_bottom);
    else
        m_settings.m_bottom.m_distance = 0.0f;
}

void CameraModifierComponent::ClampSide(CameraModifier::Side& side)
{
    side.m_distance = Max(0.0f, side.m_distance);
    side.m_timeIn = Max(0.0f, side.m_timeIn);
    side.m_timeOut = Max(0.0f, side.m_timeOut);
    side.m_wait = Max(0.0f, side.m_wait);
}

void CameraModifierComponent::UpdateSide(f32 time, const CameraModifier::Side& side, SideState& state, f32& offset, f32& unk)
{
    if (state.m_phase == SideState::Phase_None)
        return;
    state.m_start += time * state.m_startSpeed;
    state.m_start = Max(s_minStart, state.m_start);
    f32 start;
    if (state.m_start <= 0.0f)
        start = 0.0f;
    else
        start = side.m_distance * m_curve.GetValue(state.m_start);
    state.m_progress += time * state.m_speed;
    state.m_progress = Clamp(state.m_progress, s_minProgress, s_maxProgress);
    if (state.m_phase == SideState::Phase_Wait && 0.0f == start)
    {
        if (state.m_progress >= 1.0f)
        {
            state.m_phase = SideState::Phase_Out;
            state.SetDuration(-side.m_timeOut);
        }
    }
    else
    {
        offset = start + (side.m_distance - start) * m_curve.GetValue(state.m_progress);
        if (0.0f == start)
        {
            if (state.m_phase == SideState::Phase_Out && 0.0f == state.m_progress)
            {
                unk = 0.0f;
                state.m_phase = SideState::Phase_None;
            }
            else if (state.m_phase == SideState::Phase_In && state.m_progress >= 1.0f)
            {
                state.m_progress = 0.0f;
                state.SetDuration(side.m_wait);
                state.m_phase = SideState::Phase_Wait;
            }
        }
    }
}

void CameraModifierComponent::Update(f32 time)
{
    if (m_lastPosition != m_actor->GetPosition())
    {
        UpdatePlace();
        m_lastPosition = m_actor->GetPosition();
    }
    UpdateBounds();
    UpdateSide(time, m_settings.m_left, m_left, m_minOffset.m_x, m_unk1C0.m_x);
    UpdateSide(time, m_settings.m_right, m_right, m_maxOffset.m_x, m_unk1C8.m_x);
    UpdateSide(time, m_settings.m_bottom, m_bottom, m_minOffset.m_y, m_unk1C0.m_y);
    UpdateSide(time, m_settings.m_top, m_top, m_maxOffset.m_y, m_unk1C8.m_y);
}

Aabb CameraModifierComponent::GetLimits() const
{
    return Aabb(m_actor->GetFlatBounds().GetMin() - m_minOffset, m_actor->GetFlatBounds().GetMax() + m_maxOffset);
}

Aabb CameraModifierComponent::GetArea() const
{
    Vec2 max(m_settings.m_right.m_distance, m_settings.m_top.m_distance);
    Vec2 min(m_settings.m_left.m_distance, m_settings.m_bottom.m_distance);
    return Aabb(m_actor->GetFlatBounds().GetMin() - min, m_actor->GetFlatBounds().GetMax() + max);
}

void CameraModifierComponent::ResetArea()
{
    if (m_settings.HasSides())
    {
        m_right.Reset();
        m_left.Reset();
        m_top.Reset();
        m_bottom.Reset();
        m_minOffset = Vec2::c_zero;
        m_maxOffset = Vec2::c_zero;
    }
}

void CameraModifierComponent::Register()
{
    if (!m_isRegistered && m_isActive)
    {
        m_isRegistered = 1;
        if (m_cameras & CameraControllerManager::Camera_Main)
            CameraControllerManager::Get(CameraControllerManager::Camera_Main)->AddModifier(this);
    }
}

void CameraModifierComponent::Unregister()
{
    if (m_isRegistered)
    {
        m_isRegistered = 0;
        if (m_cameras & CameraControllerManager::Camera_Main)
            CameraControllerManager::Get(CameraControllerManager::Camera_Main)->RemoveModifier(this);
    }
}

}  // namespace engine

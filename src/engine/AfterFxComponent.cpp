#include "AfterFxComponent.h"

#include "Actor.h"
#include "LinkComponent.h"
#include "Serializer.h"

#pragma inline_max_size(256)

namespace engine {

// Changes the alpha value of an object
void SetObjectAlpha(Pickable* object, f32 alpha);
// Does it later for an object that is farther away. Returns whether it is done
bbool FadeWithDistance(Pickable* object, const Vec2& center, f32 speed, f32 time, f32 duration, bbool fadeIn);

void AfterFxComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AfterFxComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

inline AfterFxParameters::AfterFxParameters()
{
    m_type = 0;
    m_unk44 = 0.0f;
    m_unk48 = 1;
    for (u32 i = 0; i < c_numberCount; ++i)
        m_floats.push_back(1.0f);
    for (u32 i = 0; i < c_numberCount; ++i)
        m_ints.push_back(0);
    for (u32 i = 0; i < c_numberCount; ++i)
        m_vectors.push_back(Vec3::c_zero);
    for (u32 i = 0; i < c_colorCount; ++i)
        m_colors.push_back(Color::Zero());
    m_unk4C = 0;
    m_color = Color::Zero();
    m_blendMode = 0;
    m_colorDepth = 0.0f;
    m_depth = 0.0f;
    m_unk6C = 0;
}

AfterFxComponent::AfterFxComponent()
    : m_unk3C(0)
{
    m_parameters = new (MemoryId_AfterFx) AfterFxParameters;
    m_isStopped = 0;
    m_animation = NULL;
    m_blendMode = 0;
    m_color = Color::Black();
    m_link = NULL;
    m_isRunning = 0;
    m_time = 0.0f;
    m_enabled = 1;
}

AfterFxComponent::~AfterFxComponent()
{
    delete m_parameters;
    m_parameters = NULL;
}

void AfterFxComponent::Update(f32 time)
{
    if (m_enabled)
    {
        if (m_animation)
            m_animation->Update(time);
        if (GetTemplate()->m_colorFunction.IsUsed())
            SetColor(Mix(GetTemplate()->m_startColor, GetTemplate()->m_endColor, GetTemplate()->m_colorFunction.Get(m_inputs, 0.0f, time)));
        if (GetTemplate()->m_type == 9 || GetTemplate()->m_type == 16)
            m_blendMode = 0;
        if (GetTemplate()->m_type)
        {
            u32 functionCount = GetTemplate()->m_functions.size();
            u32 floatCount = GetTemplate()->m_floats.size();
            u32 intCount = GetTemplate()->m_ints.size();
            u32 vectorCount = GetTemplate()->m_vectors.size();
            u32 colorCount = GetTemplate()->m_colors.size();
            for (u32 i = 0; i < AfterFxParameters::c_numberCount; ++i)
            {
                if (i < functionCount && GetTemplate()->m_functions[i].IsUsed())
                    m_parameters->SetFloat(i, GetTemplate()->m_functions[i].Get(m_inputs, m_parameters->GetFloat(i), time));
                else if (i < floatCount)
                    m_parameters->SetFloat(i, GetTemplate()->m_floats[i]);
            }
            for (u32 i = 0; i < intCount; ++i)
                m_parameters->SetInt(i, GetTemplate()->m_ints[i]);
            for (u32 i = 0; i < vectorCount; ++i)
                m_parameters->SetVector(i, GetTemplate()->GetVector(i));
            for (u32 i = 0; i < colorCount; ++i)
                m_parameters->SetColor(i, GetTemplate()->GetColor(i));
        }
        if (m_isRunning)
        {
            SetInput(0x1CA61CEC, m_time);  // "timer"
            Fade(time);
            m_time += time;
        }
    }
    UpdateBounds();
}

void AfterFxComponent::Draw(void* unk)
{
    if (m_enabled && GetTemplate()->m_type)
    {
        m_parameters->m_blendMode = m_blendMode;
        f32 colorDepth = 0.0f;
        f32 depth = 5.0f * m_actor->GetDepth() + GetTemplate()->GetDepth();
        if (m_blendMode == 1)
        {
            m_parameters->SetColor(m_color);
            colorDepth = 5.0f * m_actor->GetDepth() + GetTemplate()->GetColorDepth();
        }
        m_parameters->m_colorDepth = colorDepth;
        m_parameters->m_depth = depth;
    }
}

void AfterFxComponent::Load(u32 mode)
{
    TextureReference texture = GetTemplate()->m_texture;
    m_parameters->SetTexture(0, texture);
    SetColor(GetTemplate()->m_color);
    m_parameters->m_blendMode = m_blendMode = GetTemplate()->m_blendMode;
    m_parameters->m_type = GetTemplate()->m_type;
    m_parameters->m_unk4C = GetTemplate()->m_unk18;
    for (u32 i = 0; i < m_inputs.size(); ++i)
        m_inputs[i].Reset();
    u32 count = GetTemplate()->m_inputs.size();
    m_inputs.resize(count);
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        input.Init(GetTemplate()->m_inputs[i]);
    }
    m_actor->AddListener(EventTrigger::c_id, this);
    m_actor->AddListener(EventSetFloatInput::c_id, this);
    m_actor->AddListener(EventSetUintInput::c_id, this);
    m_actor->AddListener(EventUnk72A2AA9D::c_id, this);
    m_link = m_actor->GetComponent<LinkComponent>();
    m_isRunning = 0;
    m_time = 0.0f;
    UpdateBounds();
}

void AfterFxComponent::ReceiveEvent(GameEvent* event)
{
    if (EventTrigger* trigger = DynamicCast<EventTrigger>(event, EventTrigger::c_id))
    {
        if (trigger->IsStart())
        {
            m_isRunning = 1;
            m_isStopped = 0;
        }
        else
        {
            m_isRunning = 0;
            m_isStopped = 1;
        }
    }
    else if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
        SetInput(input->GetName(), input->GetValue());
    else if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
        SetInput(input->GetName(), input->GetValue());
    else if (event->IsClass(EventUnk72A2AA9D::c_id))
    {
        m_time = 0.0f;
        Fade(0.0f);
    }
}

void AfterFxComponent::Fade(f32 time)
{
    f32 duration = GetTemplate()->m_duration;
    if (m_time + time > duration)
    {
        if (m_time <= duration && GetTemplate()->m_disableAtEnd)
            m_enabled = 0;
        return;
    }
    switch (GetTemplate()->m_fadeMode)
    {
    case AfterFxComponentTemplate::FadeMode_Alpha:
        if (LinkComponent* link = m_link)
        {
            f32 position = Clamp(m_time / GetTemplate()->m_fadeTime, 0.0f, 1.0f);
            f32 end = GetTemplate()->m_fadeIn ? 1.0f : 0.0f;
            f32 start = 1.0f - end;
            f32 alpha = Mix(start, end, position);
            for (Vector<LinkComponent::Child>::Iterator i = link->GetChildren().begin(); i != link->GetChildren().end(); ++i)
            {
                Pickable* object = m_actor->FindObject(&i->GetPath());
                if (object)
                    SetObjectAlpha(object, alpha);
            }
        }
        break;
    case AfterFxComponentTemplate::FadeMode_Wave:
        if (LinkComponent* link = m_link)
        {
            for (Vector<LinkComponent::Child>::Iterator i = link->GetChildren().begin(); i != link->GetChildren().end(); ++i)
            {
                Pickable* object = m_actor->FindObject(&i->GetPath());
                Vec2 center = reinterpret_cast<const Vec2&>(m_actor->GetPosition());
                f32 duration = GetTemplate()->m_fadeTime;
                FadeWithDistance(object, center, GetTemplate()->m_waveSpeed, m_time, duration, GetTemplate()->m_fadeIn);
            }
        }
        break;
    }
}

void AfterFxComponent::UpdateBounds()
{
    const AfterFxComponentTemplate* t = GetTemplate();
    Aabb area(t->m_minBounds, t->m_maxBounds, m_actor->GetScale(), reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    Aabb bounds(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    bounds.Add(area);
    m_actor->AddToBounds(bounds);
}

void AfterFxComponentTemplate::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AfterFxComponentTemplate::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeNumbers(serializer, m_floats);
    SerializeNumbers(serializer, m_ints);
    SerializeVector(serializer, m_inputs, flags);
}

}  // namespace engine

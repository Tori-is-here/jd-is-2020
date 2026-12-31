#include "CameraSettingsComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "Serializer.h"

namespace engine {

void CameraSettingsComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraSettingsComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_speedInput);
    serializer.SerializeId(NULL, m_unk0Input);
    serializer.SerializeId(NULL, m_unk4Input);
    serializer.SerializeId(NULL, m_unk8Input);
}

// The numbers of names that aren't known
CameraSettingsComponent_Template::CameraSettingsComponent_Template()
    : m_speedInput(0x3CAB7552), m_unk0Input(0x75D05111), m_unk4Input(0x92814F97), m_unk8Input(0xDC08B934)
{
}

void CameraSettingsComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraSettingsComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_unk0);
    serializer.SerializeF32(NULL, m_unk8);
    serializer.SerializeF32(NULL, m_unk4);
}

CameraSettingsComponent::CameraSettingsComponent()
    : m_unk0(0.0f), m_unk0ToSet(0.0f), m_unk4(0.0f), m_unk4ToSet(0.0f), m_unk8(0.0f), m_unk8ToSet(0.0f), m_speed(0.0f)
{
}

void CameraSettingsComponent::Draw(void* views)
{
    const Vector<View*>& list = *static_cast<const Vector<View*>*>(views);
    for (View* const* i = list.begin(); i != list.end(); ++i)
    {
        if (*i)
            Apply(*i);
    }
}

void CameraSettingsComponent::Load(u32 mode) { m_actor->AddListener(EventSetFloatInput::c_id, this); }

void CameraSettingsComponent::ReceiveEvent(GameEvent* event)
{
    if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
    {
        StringId name = input->GetName();
        if (GetTemplate()->GetSpeedInput() == name)
            m_speed = input->GetValue();
        else if (GetTemplate()->GetUnk0Input() == name)
            m_unk0ToSet = input->GetValue();
        else if (GetTemplate()->GetUnk4Input() == name)
            m_unk4ToSet = input->GetValue();
        else if (GetTemplate()->GetUnk8Input() == name)
            m_unk8ToSet = input->GetValue();
    }
}

// Goes a part of the way from x to the target
static inline f32 Blend(f32 target, f32 part, f32 x) { return x + part * (target - x); }

void CameraSettingsComponent::Apply(View* view)
{
    if (m_unk8 > 0.0f)
        view->GetCamera()->SetUnk8(Blend(m_unk8, m_speed, view->GetCamera()->m_unk8));
    if (m_unk0 > 0.0f)
        view->GetCamera()->m_unk0 = Blend(m_unk0, m_speed, view->GetCamera()->m_unk0);
    if (m_unk4 > 0.0f)
        view->GetCamera()->m_unk4 = Blend(m_unk4, m_speed, view->GetCamera()->m_unk4);
    if (m_unk8ToSet > 0.0f)
    {
        view->GetCamera()->SetUnk8(m_unk8ToSet);
        m_unk8ToSet = 0.0f;
    }
    if (m_unk4ToSet > 0.0f)
    {
        view->GetCamera()->m_unk4 = m_unk4ToSet;
        m_unk4ToSet = 0.0f;
    }
    if (m_unk0ToSet > 0.0f)
    {
        view->GetCamera()->m_unk0 = m_unk0ToSet;
        m_unk0ToSet = 0.0f;
    }
}

}  // namespace engine

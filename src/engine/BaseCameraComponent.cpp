#include "BaseCameraComponent.h"

#include "Serializer.h"

namespace engine {

void BaseCameraComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isRemote);
}

void BaseCameraComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_startsEnabled);
    serializer.SerializeF32(NULL, m_time);
}

BaseCameraComponent_Template::BaseCameraComponent_Template() : m_startsEnabled(0), m_time(0.03f) {}

BaseCameraComponent_Template::~BaseCameraComponent_Template() {}

BaseCameraComponent::BaseCameraComponent() : m_manager(NULL), m_isRemote(0) {}

BaseCameraComponent::~BaseCameraComponent() {}

void BaseCameraComponent::Start()
{
    m_manager = m_isRemote ? NULL : CameraControllerManager::Get(CameraControllerManager::Camera_Main);
    if (m_manager)
        m_manager->Add(this);
}

void BaseCameraComponent::Stop()
{
    if (m_manager)
        m_manager->Remove(this);
}

void BaseCameraComponent::Activate()
{
    if (m_manager && GetTemplate()->StartsEnabled())
        m_manager->Activate(this, 1.0f);
}

void BaseCameraComponent::Deactivate()
{
    if (m_manager)
        m_manager->Deactivate(this, 1.0f);
}

void BaseCameraComponent::SetEnabled(bbool x)
{
    if (m_manager)
    {
        if (x)
            m_manager->Activate(this, GetTemplate()->GetTime());
        else
            m_manager->Deactivate(this, GetTemplate()->GetTime());
    }
}

}  // namespace engine

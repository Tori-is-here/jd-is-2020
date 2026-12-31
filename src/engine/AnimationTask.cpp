#include "AnimLightComponent.h"

namespace engine {

static s32 s_unk = -1;

void AnimationTask::Run(bbool now)
{
    m_work.Run();
}

void AnimationWork::Run(AnimLightComponent* component, bbool updateBones, bbool updateMesh)
{
    AnimationMesh* mesh = component->GetMesh();
    if (updateBones)
    {
        mesh->m_data.UpdateBones();
        component->SendEvents();
        component->OnBonesUpdated();
    }
    if (updateMesh)
        component->UpdateMesh();
}

void AnimationWork::Run()
{
    Run(m_component, m_updateBones, m_updateMesh);
}

s32 AnimationTask::Unk0C()
{
    return s_unk;
}

} // namespace engine

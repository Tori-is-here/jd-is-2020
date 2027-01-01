#include "Frise.h"

namespace engine {

void Frise::DestroyFluid()
{
    if (m_fluid)
    {
        m_fluid->m_surface.Unk802A6264();
        delete m_fluid;
        m_fluid = NULL;
    }
}

void Frise::CreateFluid()
{
    FriseConfig* config = GetConfig();
    m_fluid = new (MemoryId_Frise) FriseFluid;
    m_fluid->m_surface.Unk802A1600(this);
    m_fluid->m_surface.m_unk60 = config->m_isSolid;
    m_fluid->m_surface.m_parts = config->m_fluidParts;
    m_fluid->m_surface.m_unk64 = config->m_unk254;
    if (config->m_front.m_isUsed)
    {
        f32 depth = config->m_front.m_unk10 - config->m_front.m_unk8;
        m_unk188 = Min(m_unk188, depth);
        m_unk18C = Max(m_unk18C, depth);
    }
    if (config->m_back.m_isUsed)
    {
        f32 depth = config->m_back.m_unk10 + config->m_back.m_unk8;
        m_unk188 = Min(m_unk188, depth);
        m_unk18C = Max(m_unk18C, depth);
    }
}

}  // namespace engine

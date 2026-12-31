#include "RenderTarget.h"

#include "GfxAdapter.h"
#include "ResourceKey.h"

namespace engine {

RenderTarget* GfxAdapter::CreateTarget()
{
    if (!m_renderTargets)
        m_renderTargets = new (MemoryId_AfterFx) RenderTargetList;
    RenderTarget* target = new (MemoryId_AfterFx) RenderTarget;
    target->Load();
    m_renderTargets->Add(target);
    return target;
}

void GfxAdapter::DestroyTarget(RenderTarget* target)
{
    if (target)
    {
        target->Unload();
        if (m_renderTargets)
            m_renderTargets->Remove(target);
    }
}

RenderTarget::RenderTarget()
{
    m_unk28 = 0;
    m_unk10 = 0;
    m_unk14 = 0;
    m_unk18 = 0;
    m_unk1C = 0;
    m_color = 0;
    m_area.m_left = 0;
    m_area.m_top = 0;
    m_area.m_right = 0;
    m_area.m_bottom = 0;
    m_texture = NULL;
}

void RenderTarget::Load()
{
    m_texture = GetResources()->Acquire(0, ResourceKey());
}

void RenderTarget::Begin()
{
    GetGfx()->BeginTarget(this);
}

void RenderTarget::End()
{
    GetGfx()->EndTarget(this);
}

void RenderTarget::Release()
{
    GetGfx()->ReleaseTarget(this);
}

void RenderTarget::SetSize(f32 width, f32 height)
{
    m_area.m_left = 0;
    m_area.m_top = 0;
    m_area.m_right = width;
    m_area.m_bottom = height;
    GetGfx()->InitTarget(this);
}

void RenderTarget::Unload()
{
    GetGfx()->ReleaseTarget(this);
    if (m_texture)
    {
        GetResources()->Release(m_texture);
        m_texture = NULL;
    }
}

RenderTargetList::RenderTargetList()
{
    m_count = 0;
}

RenderTargetList::~RenderTargetList()
{
    Clear();
}

void RenderTargetList::Clear()
{
    for (u32 i = 0; i < m_targets.size(); ++i)
    {
        m_targets[i]->Unload();
        delete m_targets[i];
    }
}

void RenderTargetList::Add(RenderTarget* target)
{
    m_targets.push_back(target);
    ++m_count;
}

void RenderTargetList::Remove(RenderTarget* target)
{
    Vector<RenderTarget*>::Iterator i = Find(m_targets.begin(), m_targets.end(), target);
    if (m_targets.begin().m_p + m_targets.size() != i.m_p)
    {
        m_targets.erase(i);
        --m_count;
    }
    delete target;
}

}  // namespace engine

#include "GfxAdapter.h"

namespace engine {

void RenderPass::Begin(const RenderContext& context, bbool unk)
{
    GetGfx()->BeginPass(context.m_pass);
    if (context.m_clears)
        GetGfx()->Clear(1, context.m_clearColor.m_r, context.m_clearColor.m_g, context.m_clearColor.m_b, context.m_clearColor.m_a);
}

void RenderPass::End(const RenderContext& context, bbool unk)
{
    if (unk)
        GetGfx()->EndPass(context.m_pass);
}

void RenderPass::Resume(const RenderContext& context, bbool unk)
{
    GetGfx()->BeginPass(context.m_pass);
}

void RenderPass::Suspend(const RenderContext& context, bbool unk)
{
    if (unk)
        GetGfx()->EndPass(context.m_pass);
}

}  // namespace engine

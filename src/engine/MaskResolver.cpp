#include "GfxAdapter.h"
#include "MaskResolver.h"

namespace engine {

void MaskResolver::Draw(const RenderContext& context, GfxAdapter& gfx)
{
    gfx.ResolveMasks(context, *this);
}

}  // namespace engine

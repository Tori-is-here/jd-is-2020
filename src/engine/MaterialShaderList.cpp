#include "Engine.h"
#include "MaterialShaderList.h"

namespace engine {

MaterialShaderList::MaterialShaderList() {}

MaterialShaderList::~MaterialShaderList() {}

GFXMaterialShader_Template* MaterialShaderList::Load(Path& path)
{
    if (path.IsDefault())
        return NULL;
    return g_engine.m_resources->GetTemplate<GFXMaterialShader_Template>(path, ObjectReference());
}

void MaterialShaderList::Unload(GFXMaterialShader_Template* shader)
{
    if (shader && shader != &GFXMaterialShader_Template::s_default)
        g_engine.m_resources->ReleaseTemplate(shader->GetPath(), ObjectReference());
}

}  // namespace engine

#ifndef ENGINE_MATERIAL_SHADER_LIST_H
#define ENGINE_MATERIAL_SHADER_LIST_H

#include "FriseConfig.h"

namespace engine {

// The shaders that are in use, by their files
class MaterialShaderList {
public:
    MaterialShaderList();
    ~MaterialShaderList();

    static MaterialShaderList& GetInstance()
    {
        static MaterialShaderList s_instance;
        return s_instance;
    }

    GFXMaterialShader_Template* Load(Path& path);
    void Unload(GFXMaterialShader_Template* shader);

private:
    u8 m_unk0[0x30];
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_SHADER_LIST_H

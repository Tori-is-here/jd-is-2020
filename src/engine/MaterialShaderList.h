#ifndef ENGINE_MATERIAL_SHADER_LIST_H
#define ENGINE_MATERIAL_SHADER_LIST_H

#include "FileListLoader.h"
#include "GFXMaterialShader_Template.h"
#include "SmallVector.h"

namespace engine {

// The shaders that are in use, by their files
class MaterialShaderList : public FileListLoader {
public:
    MaterialShaderList();
    virtual ~MaterialShaderList();

    static MaterialShaderList& GetInstance()
    {
        static MaterialShaderList s_instance;
        return s_instance;
    }

    GFXMaterialShader_Template* Load(Path& path);
    void Unload(GFXMaterialShader_Template* shader);
    // Nothing counts the materials
    void OnUsed(GFXMaterialShader_Template* shader) {}
    void OnReleased(GFXMaterialShader_Template* shader) {}

private:
    // Nothing uses them
    struct Shaders {
        SmallVector<GFXMaterialShader_Template*, 1, 5> m_unk0;
        Vector<u32> m_unk14;
    };

    Shaders m_shaders;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_SHADER_LIST_H

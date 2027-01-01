#ifndef ENGINE_FRISE_CONFIG_H
#define ENGINE_FRISE_CONFIG_H

#include "Mesh.h"
#include "Template.h"

namespace engine {

// What friezes that look the same have in common. The name of the class is
// confirmed by its id
class FriseConfig : public TemplatePickable {
public:
    static const u32 c_id = 0xFEEFD98D;

    enum Kind {
        Kind_Fluid = 4,
        Kind_Unk7 = 7
    };

    // A picture and the numbers that belong to it
    struct Texture {
        u8 m_unk0[0x198];
        SharedTemplate* m_shader;
    };

    struct Unk284 {
        u8 m_unk0[0x44];
        SharedTemplate* m_unk44;
        SharedTemplate* m_unk48;
        u8 m_unk4C[0x20];
    };

    bbool HasFluid() const { return m_kind == Kind_Fluid || m_kind == Kind_Unk7; }

    u8 m_unk48[0x24];
    Vector<Texture> m_textures;
    StringId m_unk78;
    u8 m_unk7C[0x48];
    SharedTemplate* m_unkC4;
    SharedTemplate* m_unkC8;
    SharedTemplate* m_unkCC;
    u8 m_unkD0[4];
    bbool m_unkD4;
    u8 m_unkD8[0x54];
    u32 m_kind;
    u8 m_unk130[0x70];
    f32 m_unk1A0;
    f32 m_unk1A4;
    u8 m_unk1A8[0xC4];
    u32 m_unk26C;
    u8 m_unk270[0x14];
    Vector<Unk284> m_unk284;
    u8 m_unk290[0x10];
    PrimitiveParameters m_parameters;
};

// The shaders that are in use, by their files
class GFXMaterialShader_Template : public TemplateObject {
public:
    static const u32 c_id = 0xE6A935E1;
};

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

#endif  // ENGINE_FRISE_CONFIG_H

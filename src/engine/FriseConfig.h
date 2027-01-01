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
        const Path& GetPath() const { return m_path ? *m_path : Path::c_empty; }

        u8 m_unk0[4];
        Path m_collisionMaterial;
        union {
            u32 m_color;
            u8 m_colorParts[4];
        };
        f32 m_collisionHeight;
        bbool m_isSolid;
        bbool m_unk28;
        bbool m_unk2C;
        Vec2 m_unk30;
        Vec2 m_unk38;
        u8 m_unk40[0x24];
        f32 m_fillHeight;
        u8 m_unk68;
        u8 m_unk69;
        u8 m_unk6A[0xF2];
        Path* m_path;
        u8 m_unk160[0x38];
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
    Path m_path;
    Path m_lastMaterial;
    Path m_firstMaterial;
    SharedTemplate* m_unkC4;
    SharedTemplate* m_unkC8;
    SharedTemplate* m_unkCC;
    u8 m_unkD0[4];
    bbool m_unkD4;
    f32 m_origin;  // of the line in the picture, 0 at its low side and 1 at its high side
    f32 m_unkDC;
    f32 m_unkE0;
    f32 m_unkE4;
    f32 m_unkE8;
    f32 m_unkEC;
    f32 m_unkF0;
    u8 m_unkF4[0xC];
    f32 m_unk100;
    u8 m_unk104[4];
    bbool m_unk108;
    bbool m_unk10C;
    u8 m_unk110[0x10];
    f32 m_unk120;
    Vec2 m_unk124;
    u32 m_kind;
    f32 m_unk130;
    f32 m_unk134;
    f32 m_unk138;
    u8 m_unk13C[0x14];
    f32 m_collisionHeight;
    bbool m_isSolid;
    Vec2 m_unk158;
    Vec2 m_unk160;
    bbool m_isReversed;
    u32 m_secondSide;
    f32 m_unk170;
    bbool m_unk174;
    f32 m_unk178;
    bbool m_isFillSmooth;
    f32 m_fillSmoothness;
    f32 m_fillHeight;
    f32 m_fillAngle;
    Vec2 m_fillSize;
    u8 m_unk194[4];
    s32 m_unk198;
    f32 m_fillDepth;
    f32 m_unk1A0;
    f32 m_unk1A4;
    u8 m_unk1A8[0x10];
    f32 m_unk1B8;
    f32 m_unk1BC;
    u8 m_unk1C0[8];
    f32 m_unk1C8;
    u8 m_unk1CC[0xA0];
    u32 m_unk26C;
    u8 m_unk270[0x14];
    Vector<Unk284> m_unk284;
    s32 m_unk290;
    u8 m_unk294[0xC];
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

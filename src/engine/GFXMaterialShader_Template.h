#ifndef ENGINE_GFX_MATERIAL_SHADER_TEMPLATE_H
#define ENGINE_GFX_MATERIAL_SHADER_TEMPLATE_H

#include "Color.h"
#include "ShaderParameters.h"
#include "Template.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

// Where a part of a texture is on the surface
struct TextureTransform {
    TextureTransform() : m_position(0.0f, 0.0f), m_movesX(0), m_movesY(0), m_angle(0.0f), m_rotationCenter(0.5f, 0.5f), m_rotates(0), m_scale(1.0f, 1.0f), m_center(0.5f, 0.5f) {}
    TextureTransform(const TextureTransform& x)
    {
        m_position.m_x = x.m_position.m_x;
        m_position.m_y = x.m_position.m_y;
        m_movesX = x.m_movesX;
        m_movesY = x.m_movesY;
        m_angle = x.m_angle;
        m_rotationCenter.m_x = x.m_rotationCenter.m_x;
        m_rotationCenter.m_y = x.m_rotationCenter.m_y;
        m_rotates = x.m_rotates;
        m_scale.m_x = x.m_scale.m_x;
        m_scale.m_y = x.m_scale.m_y;
        m_center.m_x = x.m_center.m_x;
        m_center.m_y = x.m_center.m_y;
    }

    Vec2 m_position;
    // Whether they are speeds
    bbool m_movesX;
    bbool m_movesY;
    f32 m_angle;
    Vec2 m_rotationCenter;
    bbool m_rotates;
    Vec2 m_scale;
    Vec2 m_center;
};

// One of the textures of a material
struct TextureLayer {
    TextureLayer() : m_isUsed(0), m_unk4(0), m_unk8(0), m_unkC(1), m_color(1.0f, 1.0f, 1.0f, 1.0f), m_unk2C(5), m_isUsedByDefault(0) {}

    bbool m_isUsed;
    u32 m_unk4;
    u32 m_unk8;
    u32 m_unkC;
    Vector<TextureTransform> m_transforms;
    Color m_color;
    u32 m_unk2C;
    bbool m_isUsedByDefault;
};

// The first numbers describe fog that depends on the distance from the camera
struct MaterialValues {
    enum Float {
        Float_FogNear,
        Float_FogFar,
        Float_FogDensity,
        Float_Unk3,
        c_floatCount
    };
    enum Integer {
        Integer_FogMode,
        c_integerCount
    };
    enum FogMode {
        FogMode_Linear,
        FogMode_Exponential,
        FogMode_ExponentialSquared,
        FogMode_Constant
    };
    static const u32 c_vectorCount = 5;
    static const u32 c_layerCount = 4;
};
typedef ShaderParameters<MaterialValues::c_floatCount, MaterialValues::c_integerCount, MaterialValues::c_vectorCount> MaterialShaderParameters;

// How the graphics code draws a kind of surface
class GFXMaterialShader_Template : public SharedTemplate {
public:
    static const u32 c_id = 0xE6A935E1;
    // For materials without a shader
    static GFXMaterialShader_Template s_default;

    GFXMaterialShader_Template();
    virtual ~GFXMaterialShader_Template();

    const TextureLayer& GetLayer(s32 i) const { return m_layers[i]; }

    u32 m_unk30;
    Vector<u32> m_unk34;
    u32 m_unk40;
    MaterialShaderParameters m_parameters;
    u32 m_unkA8;
    u32 m_unkAC;
    u32 m_unkB0;
    u32 m_unkB4;
    u32 m_unkB8;
    bbool m_unkBC;
    u32 m_unkC0;
    u32 m_unkC4;
    u32 m_unkC8;
    u32 m_unkCC;
    u32 m_unkD0;
    u32 m_unkD4;
    TextureLayer m_layers[MaterialValues::c_layerCount];
};

}  // namespace engine

#endif  // ENGINE_GFX_MATERIAL_SHADER_TEMPLATE_H

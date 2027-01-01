#ifndef ENGINE_FRISE_CONFIG_H
#define ENGINE_FRISE_CONFIG_H

#include "Mesh.h"
#include "Template.h"
#include "FluidConfig.h"
#include "Material.h"
#include "Texture.h"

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
        Vec2 m_speed;  // of the picture on the surface
        f32 m_angularSpeed;
        bbool m_hasSecondLayer;  // the same for the second texture
        Vec2 m_secondScale;
        Vec2 m_secondSpeed;
        f32 m_secondAngularSpeed;
        f32 m_fillHeight;
        u8 m_unk68;
        u8 m_unk69;
        u8 m_unk6A[2];
        Material m_material;
        Path* m_path;
        u8 m_unk160[0x38];
        SharedTemplate* m_shader;
    };

    // How the moving part moves
    struct Wave {
        f32 m_unk0;
        f32 m_unk4;
        f32 m_unk8;
        f32 m_unkC;
        f32 m_unk10;  // these are added for each vertex
        f32 m_unk14;
        f32 m_unk18;
        f32 m_unk1C;
        f32 m_unk20;
        bbool m_hasAngle;  // or it is that of the line
        f32 m_angle;
    };

    // For the depth of a fluid
    struct FluidDepth {
        bbool m_isUsed;
        f32 m_unk4;
        f32 m_unk8;
        f32 m_unkC;
        f32 m_unk10;
    };

    bbool HasFluid() const { return m_kind == Kind_Fluid || m_kind == Kind_Unk7; }

    Vector<s32> m_directionTextures;  // for each 22.5 degrees
    u8 m_unk54[0xC];
    Vector<s32> m_sideTextures;  // -1 for the first texture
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
    f32 m_jointGap;
    f32 m_jointScale;
    bbool m_areJointsTurned;
    f32 m_unk100;
    f32 m_unk104;
    bbool m_unk108;
    bbool m_unk10C;
    bbool m_unk110;
    f32 m_jointAngle;  // how sharp a bend is that starts a new run
    Vec2 m_endScale;
    f32 m_unk120;
    Vec2 m_unk124;
    u32 m_kind;
    f32 m_unk130;
    f32 m_unk134;
    f32 m_unk138;
    u8 m_unk13C[8];
    bbool m_areEndsInLine;  // the pictures of the ends are beside the one of the line
    bbool m_areBendsSmooth;
    f32 m_cornerSmoothness;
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
    Wave m_wave;
    u8 m_unk1CC[4];
    f32 m_waveDamping;  // what is left of the speed
    f32 m_waveStep;     // from the speed to the height
    f32 m_waveReturn;   // to the height at rest
    f32 m_startDamping;
    f32 m_endDamping;
    f32 m_dampedLength;  // at the start and the end
    f32 m_restHeight;
    f32 m_waveSpread;  // to the points beside it
    f32 m_highestWave;
    f32 m_lowestWave;
    f32 m_waveStrength;
    f32 m_waveDistance;  // between two points
    u32 m_wavePointsPerLine;
    f32 m_enterStrength;
    f32 m_leaveStrength;
    f32 m_waveReach;
    u32 m_unk210;
    u32 m_unk214;
    f32 m_unk218;
    f32 m_unk21C;
    f32 m_unk220;
    Vec2 m_unk224;
    FluidDepth m_front;
    FluidDepth m_back;
    f32 m_unk254;
    f32 m_waveWidth;
    u32 m_waveCount;  // the heights of these are added
    f32 m_maxWave;  // that one object can make
    u32 m_unk264;  // number of collision lines of a fluid
    f32 m_waveBlend;  // what is left of the shown height, or 0 to show the waves as they are
    Path m_objectPath;
    Vector<FluidPartConfig> m_fluidParts;
    s32 m_unk290;
    f32 m_overlayScale;  // for the pictures over the surface
    f32 m_overlayDensity;
    u8 m_unk29C[4];
    PrimitiveParameters m_parameters;
};

class GFXMaterialShader_Template : public TemplateObject {
public:
    static const u32 c_id = 0xE6A935E1;
};

}  // namespace engine

#endif  // ENGINE_FRISE_CONFIG_H

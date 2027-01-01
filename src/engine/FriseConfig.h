#ifndef ENGINE_FRISE_CONFIG_H
#define ENGINE_FRISE_CONFIG_H

#include "FloatMath.h"
#include "FluidConfig.h"
#include "Material.h"
#include "Mesh.h"
#include "Template.h"
#include "Texture.h"

namespace engine {

// What friezes that look the same have in common. The name of the class is
// confirmed by its id
class FriseConfig : public TemplatePickable {
public:
    static const u32 c_id = 0xFEEFD98D;
    static const u32 c_directionCount = 16;

    enum Kind {
        Kind_Unk1 = 1,
        Kind_Fluid = 4,
        Kind_Unk7 = 7,
        Kind_Unk12 = 12,
        Kind_Count = 14
    };

    // The line that objects touch, for a texture. FLT_MAX or -1 where the
    // values for all textures are used
    struct TextureCollision {
        TextureCollision() : m_height(3.4028235e38f), m_isSolid(-1), m_unk8(0), m_unkC(0), m_unk10(Vec2(3.4028235e38f, 3.4028235e38f)), m_unk18(Vec2(3.4028235e38f, 3.4028235e38f)) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        f32 m_height;
        bbool m_isSolid;
        bbool m_unk8;  // which of the numbers of m_unk10 was larger
        bbool m_unkC;  // the same for m_unk18
        Vec2 m_unk10;
        Vec2 m_unk18;
    };

    // A picture and the numbers that belong to it
    struct Texture {
        Texture();
        ~Texture();

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);
        bbool Load(ResourceSet* resources);
        void SetCollisionMaterial(const Path& path);

        const Path& GetPath() const { return m_material.GetTexturePath(0).Get(); }

        StringId m_id;
        Path m_collisionMaterial;
        union {
            u32 m_color;
            u8 m_colorParts[4];
        };
        TextureCollision m_collision;
        Vec2 m_speed;  // of the picture on the surface
        f32 m_angularSpeed;
        bbool m_hasSecondLayer;  // the same for the second texture
        Vec2 m_secondScale;
        Vec2 m_secondSpeed;
        f32 m_secondAngularSpeed;
        f32 m_fillHeight;
        u8 m_unk68;  // these are like the color's last part, unless they are 255
        u8 m_unk69;
        SerializedMaterial m_material;
        GameMaterial* m_collisionObject;
    };

    // The line that objects touch
    struct Collision {
        Collision() : m_height(0.5f), m_isSolid(0), m_unk8(Vec2::c_infinity), m_unk10(Vec2::c_infinity), m_isReversed(0), m_secondSide(0), m_unk20(0.075f), m_unk24(0), m_unk28(3.4028235e38f) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        f32 m_height;
        bbool m_isSolid;
        Vec2 m_unk8;
        Vec2 m_unk10;
        bbool m_isReversed;
        u32 m_secondSide;
        f32 m_unk20;
        bbool m_unk24;
        f32 m_unk28;
    };

    // The area on one side of the line
    struct Fill {
        Fill() : m_isSmooth(0), m_smoothness(3.4028235e38f), m_height(0.5f), m_angle(Angle(0.0f)), m_size(Vec2(2.0f, 2.0f)), m_texture(-1), m_depth(0.0f) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        bbool m_isSmooth;
        f32 m_smoothness;
        f32 m_height;
        Angle m_angle;
        Vec2 m_size;
        StringId m_textureId;
        s32 m_texture;
        f32 m_depth;
    };

    // How the moving part moves
    struct Wave {
        Wave() : m_unk0(0.0f), m_unk4(Angle(0.0f)), m_unk8(1.0f), m_unkC(1.0f), m_unk10(0.0f), m_unk14(0.0f), m_unk18(1.0f), m_unk1C(1.0f), m_unk20(0.0f), m_hasAngle(0) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        f32 m_unk0;
        Angle m_unk4;
        f32 m_unk8;
        f32 m_unkC;
        f32 m_unk10;  // these are added for each vertex
        f32 m_unk14;
        f32 m_unk18;
        f32 m_unk1C;
        f32 m_unk20;
        bbool m_hasAngle;  // or it is that of the line
        Angle m_angle;
    };

    // For the depth of a fluid
    struct FluidDepth {
        FluidDepth() : m_isUsed(0), m_unk4(0.0f), m_unk8(1.0f), m_unkC(1.0f), m_unk10(0.0f) {}

        u32 m_isUsed;
        f32 m_unk4;
        f32 m_unk8;
        f32 m_unkC;
        f32 m_unk10;
    };

    // How the surface of a fluid moves
    struct Fluid {
        Fluid()
            : m_waveDamping(0.98f), m_waveStep(0.04f), m_waveReturn(0.05f), m_startDamping(0.0f), m_endDamping(0.0f), m_dampedLength(0.0f),
              m_restHeight(0.5f), m_waveSpread(0.01f), m_highestWave(1.0f), m_lowestWave(0.0f), m_waveStrength(-0.005f), m_waveDistance(0.1f),
              m_wavePointsPerLine(1), m_enterStrength(10.0f), m_leaveStrength(10.0f), m_waveReach(1.0f), m_unk210(0), m_unk214(0),
              m_unk218(Vec3::c_zero), m_unk224(Vec2::c_zero), m_unk254(0.03f), m_waveWidth(1.0f), m_waveCount(1), m_maxWave(3.4028235e38f),
              m_unk264(1), m_waveBlend(0.0f)
        {
        }

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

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
        Vec3 m_unk218;
        Vec2 m_unk224;
        FluidDepth m_front;
        FluidDepth m_back;
        f32 m_unk254;
        f32 m_waveWidth;
        u32 m_waveCount;  // the heights of these are added
        f32 m_maxWave;  // that one object can make
        u32 m_unk264;  // number of collision lines
        f32 m_waveBlend;  // what is left of the shown height, or 0 to show the waves as they are
        Path m_objectPath;
        Vector<FluidPartConfig> m_fluidParts;
    };

    // The pictures at the corners of a shape that is filled
    enum Corner {
        Corner_Unk0,
        Corner_Unk1,
        Corner_Unk2,
        Corner_Unk3,
        Corner_Count
    };

    FriseConfig() { SetDefaults(); }
    virtual ~FriseConfig();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return TemplatePickable::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<FriseConfig>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);


    void SetDefaults();
    bbool HasFluid() const { return m_kind == Kind_Fluid || m_kind == Kind_Unk7; }

    Vector<s32> m_directionTextures;  // for each 22.5 degrees, and the first one again
    Vector<StringId> m_directionIds;  // the same as names
    Vector<s32> m_sideTextures;  // -1 for the first texture
    Vector<Texture> m_textures;
    StringId m_unk78;
    Path m_path;
    Path m_lastMaterial;
    Path m_firstMaterial;
    GameMaterial* m_unkC4;
    GameMaterial* m_unkC8;
    GameMaterial* m_unkCC;
    u32 m_unkD0;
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
    Angle m_unk104;
    bbool m_unk108;
    bbool m_unk10C;
    bbool m_unk110;
    Angle m_jointAngle;  // how sharp a bend is that starts a new run
    Vec2 m_endScale;
    f32 m_unk120;
    Vec2 m_unk124;
    u32 m_kind;
    f32 m_unk130;
    f32 m_unk134;
    f32 m_unk138;
    bbool m_unk13C;
    bbool m_unk140;
    bbool m_areEndsInLine;  // the pictures of the ends are beside the one of the line
    bbool m_areBendsSmooth;
    f32 m_cornerSmoothness;
    Collision m_collision;
    Fill m_fill;
    Wave m_wave;
    ColorInteger m_unk1CC;
    Fluid m_fluid;
    s32 m_unk290;
    f32 m_overlayScale;  // for the pictures over the surface
    f32 m_overlayDensity;
    bbool m_isPrepared;
    PrimitiveParameters m_parameters;

private:
    void Prepare();
    void LimitValues();
    void FindTextures();
    void SortCollision(TextureCollision& x);
};

class GFXMaterialShader_Template : public TemplateObject {
public:
    static const u32 c_id = 0xE6A935E1;
};

}  // namespace engine

#endif  // ENGINE_FRISE_CONFIG_H

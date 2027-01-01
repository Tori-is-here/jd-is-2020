#ifndef ENGINE_MATERIAL_H
#define ENGINE_MATERIAL_H

#include "Color.h"
#include "Path.h"
#include "TextureReference.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class ResourceSet;
class Serializer;
class GFXMaterialShader_Template;
class Texture;

// Fog that depends on the distance from the camera
struct DistanceFog {
    enum Mode {
        Mode_Linear,
        Mode_Exponential,
        Mode_ExponentialSquared,
        Mode_Constant
    };

    f32 m_near;
    f32 m_far;
    f32 m_density;
    u32 m_unkC;
    u32 m_mode;
};

class MaterialShader {
public:
    const DistanceFog& GetFog() const { return m_fog; }

private:
    u8 m_unk0[0x44];
    DistanceFog m_fog;
};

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
    bbool m_isUsed;
    u32 m_unk4;
    u32 m_unk8;
    u32 m_unkC;
    Vector<TextureTransform> m_transforms;
    Color m_color;
    u32 m_unk2C;
    bbool m_isUsedByDefault;
};

// What a material has instead of the values of its shader
struct MaterialParameters {
    static const u32 c_layerCount = 4;

    DistanceFog m_fog;
    f32 m_unk14[4];
    u8 m_unk24[0x40];
    TextureLayer m_layers[c_layerCount];
    u32 m_unk134;
    u32 m_unk138;
    u32 m_unk13C;
};

// How a texture moves on the surface
struct TextureMovement {
    enum Flag {
        Flag_Speed = 1,
        Flag_AngularSpeed = 2,
        Flag_Scale = 4
    };

    void SetSpeed(const Vec2& x)
    {
        m_flags |= Flag_Speed;
        m_speed.m_x = x.m_x;
        m_speed.m_y = x.m_y;
    }
    void SetAngularSpeed(const f32& x)
    {
        m_flags |= Flag_AngularSpeed;
        m_angularSpeed = x;
    }
    void SetScale(const Vec2& x)
    {
        m_flags |= Flag_Scale;
        m_scale = x;
    }

    u32 m_flags;
    Vec2 m_speed;
    f32 m_angularSpeed;
    u8 m_unk10[4];
    Vec2 m_scale;
    u8 m_unk1C[0x14];
};

// How the graphics code draws the surface of something
class Material {
public:
    static const u32 c_textureCount = 8;

    Material();
    Material(const Material& x);
    ~Material();

    Material& operator=(const Material& x);

    const TextureReference& GetTexture(u32 i) const { return m_textures[i]; }
    void SetTexture(u32 i, const TextureReference& x);
    u32 GetAtlasTexture() const { return m_atlasTexture; }
    const Path& GetAtlasPath() const { return m_atlasPath; }

    // To or from the textures that something keeps loaded
    void AddTextures(ResourceSet* resources) const;
    void RemoveTextures(ResourceSet* resources) const;

    // The default one for NULL
    void SetShader(GFXMaterialShader_Template* shader);
    const DistanceFog& GetFog() const { return m_parameters ? m_parameters->m_fog : m_shader->GetFog(); }
    // Its own, that can be changed
    MaterialParameters& GetParameters()
    {
        CreateParameters();
        return *m_parameters;
    }
    TextureLayer& GetLayer(s32 i)
    {
        CreateParameters();
        return m_parameters->m_layers[i];
    }
    u32 GetUnkA4() const { return m_unkA4; }
    bbool HasWave() const { return m_hasWave; }
    const Vec3& GetWaveSize() const { return m_waveSize; }
    f32 GetWaveSpeed() const { return m_waveSpeed; }
    void EnableWave(bbool x) { m_hasWave = x; }
    TextureMovement& GetMovement(u32 i) { return m_movements[i]; }
    void SetUnkA8(u32 x) { m_unkA8 = x; }
    void SetUnkAC(u32 x) { m_unkAC = x; }
    void SetWaveSize(Vec3 x) { m_waveSize = x; }
    void SetWaveSpeed(f32 x) { m_waveSpeed = x; }
    void SetWave(Vec3 size, f32 speed)
    {
        m_waveSize = size;
        m_waveSpeed = speed;
    }

private:
    // If it doesn't have any
    void CreateParameters();

    TextureReference m_textures[c_textureCount];
    u32 m_unk20;
    MaterialShader* m_shader;
    MaterialParameters* m_parameters;  // if they aren't the shader's
    u8 m_unk2C[0x14];
    TextureMovement m_movements[2];
    u8 m_unkA0[4];
    u32 m_unkA4;
    u32 m_unkA8;
    u32 m_unkAC;
    u8 m_unkB0[0xC];
    bbool m_hasWave;  // of the points, see ShapeDetail
    Vec3 m_waveSize;
    f32 m_waveSpeed;
    u8 m_unkD0[4];
    u32 m_atlasTexture;  // the kind of the one that gives the shapes
    Path m_atlasPath;
};

// One whose parts are named by files
class SerializedMaterial : public Material {
public:
    static const char* GetTypeName();

    SerializedMaterial();

    void Serialize(Serializer& serializer, u32 flags);
    void Load(ResourceSet* resources);
    void Unload(ResourceSet* resources);
    bbool IsLoaded() const;

    PathPointer& GetTexturePath(u32 i) { return m_paths.m_textures[i]; }
    const PathPointer& GetTexturePath(u32 i) const { return m_paths.m_textures[i]; }

private:
    struct Paths {
        PathPointer m_textures[c_textureCount];
        PathPointer m_unk20;
    };

    Paths m_paths;
    Path m_shaderPath;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_H

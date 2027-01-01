#ifndef ENGINE_MATERIAL_H
#define ENGINE_MATERIAL_H

#include "GFXMaterialShader_Template.h"
#include "MaterialTextures.h"
#include "Path.h"
#include "TextureReference.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class ResourceSet;
class Serializer;
class Texture;

// Two numbers of the serialized form
struct MaterialPair {
    u32 m_unk0;
    u32 m_unk4;
};

// What a material has instead of the values of its shader
struct MaterialParameters {
    MaterialShaderParameters m_values;
    TextureLayer m_layers[MaterialValues::c_layerCount];
    MaterialPair m_unk134;
    u32 m_unk13C;
};

// How a texture moves on the surface
struct TextureMovement {
    enum Flag {
        Flag_Speed = 1,
        Flag_AngularSpeed = 2,
        Flag_Scale = 4
    };

    TextureMovement();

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

    // Without what changes by itself
    bool operator==(const TextureMovement& x) const
    {
        return m_unkC == x.m_unkC && m_flags == x.m_flags && m_speed == x.m_speed && m_angularSpeed == x.m_angularSpeed && m_unk24 == x.m_unk24 && m_scale == x.m_scale;
    }

    u32 m_frame;  // of the last change
    Vec2 m_position;
    Vec2 m_unkC;
    u32 m_flags;
    Vec2 m_speed;
    f32 m_angularSpeed;
    f32 m_unk24;
    Vec2 m_scale;
};

// How the graphics code draws the surface of something
class Material {
public:
    static const u32 c_textureCount = c_materialTextureCount;
    static const u32 c_movementCount = 2;

    Material();
    Material(const Material& x);
    ~Material();

    Material& operator=(const Material& x);
    bbool operator==(const Material& x) const;

    const TextureReference& GetTexture(u32 i) const { return m_textures.Get(i); }
    void SetTexture(u32 i, const TextureReference& x) { m_textures.Set(i, x); }
    void SetTextures(const MaterialTextures& x);
    u32 GetAtlasTexture() const { return m_atlasTexture; }
    const Path& GetAtlasPath() const { return m_atlasPath; }

    void AddTextures(ResourceSet* resources) const { m_textures.AddTo(resources); }
    void RemoveTextures(ResourceSet* resources) const { m_textures.RemoveFrom(resources); }

    // The default one for NULL
    void SetShader(GFXMaterialShader_Template* shader);
    const MaterialShaderParameters& GetShaderParameters() const { return m_parameters ? m_parameters->m_values : m_shader->m_parameters; }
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

protected:
    static const u32 c_useShader = 0xFFFFFFFF;

    // If it doesn't have any
    void CreateParameters();
    void DeleteParameters()
    {
        delete m_parameters;
        m_parameters = NULL;
    }
    void ReleaseShader();
    void UpdateShader();
    bbool GetUnkB4() const { return m_unkB4 == c_useShader ? m_shader->m_unkBC : m_unkB4 != 0; }
    u32 GetUnkB8() const { return m_unkB8 == c_useShader ? m_shader->m_unkC0 : m_unkB8; }

    MaterialTextures m_textures;
    GFXMaterialShader_Template* m_shader;
    MaterialParameters* m_parameters;  // if they aren't the shader's
    TextureMovement m_movements[c_movementCount];
    ShaderParameters<1, 1, 1> m_unk8C;
    u32 m_unkA4;
    u32 m_unkA8;
    u32 m_unkAC;
    s32 m_unkB0;
    u32 m_unkB4;  // if it isn't the shader's
    u32 m_unkB8;  // if it isn't the shader's
    bbool m_hasWave;  // of the points, see ShapeDetail
    Vec3 m_waveSize;
    f32 m_waveSpeed;
    u32 m_unkD0;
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
    bbool IsLoaded() const { return m_textures.IsLoaded(); }

    PathPointer& GetTexturePath(u32 i) { return m_paths.m_textures[i]; }
    const PathPointer& GetTexturePath(u32 i) const { return m_paths.m_textures[i]; }

private:
    void SerializeMembers(Serializer& serializer, u32 flags);

    MaterialTexturePaths m_paths;
    Path m_shaderPath;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_H

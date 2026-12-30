#ifndef ENGINE_MATERIAL_H
#define ENGINE_MATERIAL_H

#include "Path.h"
#include "TextureReference.h"
#include "Vec.h"

namespace engine {

class Serializer;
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
    void AddTextures(void* unk) const;
    void RemoveTextures(void* unk) const;

    const DistanceFog& GetFog() const { return m_fog ? *m_fog : m_shader->GetFog(); }
    u32 GetUnkA4() const { return m_unkA4; }
    bbool HasWave() const { return m_hasWave; }
    const Vec3& GetWaveSize() const { return m_waveSize; }
    f32 GetWaveSpeed() const { return m_waveSpeed; }
    void EnableWave(bbool x) { m_hasWave = x; }
    void SetWaveSize(Vec3 x) { m_waveSize = x; }
    void SetWaveSpeed(f32 x) { m_waveSpeed = x; }
    void SetWave(Vec3 size, f32 speed)
    {
        m_waveSize = size;
        m_waveSpeed = speed;
    }

private:
    TextureReference m_textures[c_textureCount];
    u32 m_unk20;
    MaterialShader* m_shader;
    const DistanceFog* m_fog;  // if it isn't the shader's
    u8 m_unk2C[0x78];
    u32 m_unkA4;
    u8 m_unkA8[0x14];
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
    void Load(void* unk);
    void Unload(void* unk);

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

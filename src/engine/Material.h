#ifndef ENGINE_MATERIAL_H
#define ENGINE_MATERIAL_H

#include "Path.h"
#include "TextureReference.h"
#include "Vec.h"

namespace engine {

class MaterialShader;
class Serializer;
class Texture;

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
    u8 m_unk28[0x7C];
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

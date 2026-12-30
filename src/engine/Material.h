#ifndef ENGINE_MATERIAL_H
#define ENGINE_MATERIAL_H

#include "Path.h"

namespace engine {

class MaterialShader;
class Serializer;
class Texture;

// How the graphics code draws the surface of something
class Material {
public:
    static const u32 c_textureCount = 8;

    Material();
    ~Material();

private:
    u8 m_unk0[0x24];
    MaterialShader* m_shader;
    u8 m_unk28[0xC8];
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

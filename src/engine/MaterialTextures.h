#ifndef ENGINE_MATERIAL_TEXTURES_H
#define ENGINE_MATERIAL_TEXTURES_H

#include "Path.h"
#include "TextureReference.h"

namespace engine {

class ResourceSet;
class Serializer;

static const u32 c_materialTextureCount = 8;

// The files of the textures of a material
struct MaterialTexturePaths {
    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    PathPointer m_textures[c_materialTextureCount];
    PathPointer m_unk20;
};

// The textures of a material. It is a user of each
class MaterialTextures {
public:
    static const MaterialTextures c_none;

    MaterialTextures();
    MaterialTextures(const MaterialTextures& x);
    ~MaterialTextures();

    MaterialTextures& operator=(const MaterialTextures& x);
    bool operator==(const MaterialTextures& x) const;

    const TextureReference& Get(u32 i) const { return m_textures[i]; }
    void Set(u32 i, const TextureReference& x);

    void Load(const MaterialTexturePaths& paths);
    void Clear();
    bbool IsLoaded() const;

    // To or from the textures that something keeps loaded
    void AddTo(ResourceSet* resources) const;
    void RemoveFrom(ResourceSet* resources) const;

    TextureReference m_textures[c_materialTextureCount];
    u32 m_unk20;
};

}  // namespace engine

#endif  // ENGINE_MATERIAL_TEXTURES_H

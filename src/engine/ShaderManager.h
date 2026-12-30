#ifndef ENGINE_SHADER_MANAGER_H
#define ENGINE_SHADER_MANAGER_H

#include "SmallVector.h"
#include "String8.h"
#include "Vector.h"

#include <hash_map>

namespace engine {

// A version of a shader, for one set of options
struct ShaderVariant {
    u8 m_unk0[0x10];
    void* m_program;
    u32 m_unk14;
};

struct ShaderKeyHash {
    ShaderKeyHash() {}

    size_t operator()(const u64& key) const
    {
        u32 x = u32(key >> 32) * u32(key & 0xFFFFFFFF);
        div_t result = div(x & 0x7FFFFFFF, 127773);
        result.rem = 16807 * result.rem - 2836 * result.quot;
        if (result.rem < 0)
            result.rem += 0x7FFFFFFF;
        return result.rem;
    }

    u8 m_unused;
};

// The variants by their options
typedef std::hash_map<u64, ShaderVariant, ShaderKeyHash> ShaderMap;

// What is in one shader file. The names are guesses
class Shader {
public:
    struct Option {
        String8 m_name;
    };

    ~Shader();

    void Clear();
    void* Find(u64 key, ShaderMap* map);

    ShaderMap* m_vertexShaders;
    ShaderMap* m_pixelShaders;
    u8 m_unk8[0x28];
    String8 m_name;
    SmallVector<Option*, 1, 5> m_unk3C;
    SmallVector<Option*, 1, 5> m_unk50;
    SmallVector<Option*, 1, 5> m_unk64;
};

// Keeps all shaders
class ShaderManager {
public:
    ShaderManager();
    ~ShaderManager();

    void Shutdown();

private:
    Vector<Shader*> m_shaders;
    String8 m_folder;
    u8 m_unk18[0x2C8];
};

}  // namespace engine

#endif  // ENGINE_SHADER_MANAGER_H

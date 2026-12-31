#include "ShaderManager.h"

#include "GfxAdapter.h"
#include "ThreadManager.h"

namespace engine {

static ThreadInfo s_deleteThread("Async ShaderMap Delete", 3, ThreadPriority_Normal, 0, 4, 0x10000, -1, 1, 1, 1, 0);

// The game never calls this
String8 GetShaderPath(const String8& name)
{
    String8 path("EngineData/Shaders/");
    path += name;
    path += "_";
    path += ".fxb";
    return path;
}

Shader::~Shader()
{
    Clear();
    delete m_vertexShaders;
    m_vertexShaders = NULL;
    delete m_pixelShaders;
    m_pixelShaders = NULL;
}

static u32 DeleteMap(void* argument)
{
    ShaderMap* map = static_cast<ShaderMap*>(argument);
    map->clear();
    delete map;
    return 0;
}

// It takes long if there are many
static inline void ClearMap(ShaderMap*& map)
{
    if (map->size())
    {
        if (map->size() < 1024)
            map->clear();
        else
        {
            Singleton<ThreadManager>::s_instance->Create(DeleteMap, map, &s_deleteThread);
            map = new (MemoryId_Shader) ShaderMap;
        }
    }
}

void Shader::Clear()
{
    for (u32 i = 0; i < m_unk3C.GetSize(); ++i)
    {
        delete m_unk3C[i];
        m_unk3C[i] = NULL;
    }
    m_unk3C.Clear();
    for (u32 i = 0; i < m_unk50.GetSize(); ++i)
    {
        delete m_unk50[i];
        m_unk50[i] = NULL;
    }
    m_unk50.Clear();
    for (u32 i = 0; i < m_unk64.GetSize(); ++i)
    {
        delete m_unk64[i];
        m_unk64[i] = NULL;
    }
    m_unk64.Clear();
    GetGfx()->ReleaseShader(this);
    ClearMap(m_vertexShaders);
    ClearMap(m_pixelShaders);
}

void* Shader::Find(u64 key, ShaderMap* map)
{
    ShaderMap::iterator i = map->find(key);
    return i.m_node ? i->second.m_program : NULL;
}

ShaderManager::ShaderManager()
{
    m_folder.Clear();
}

ShaderManager::~ShaderManager()
{
    Shutdown();
}

#pragma push
#pragma inline_max_total_size(200)
void ShaderManager::Shutdown()
{
    for (u32 i = 0; i < m_shaders.size(); ++i)
        delete m_shaders[i];
    m_shaders.clear();
}

#pragma pop

}  // namespace engine

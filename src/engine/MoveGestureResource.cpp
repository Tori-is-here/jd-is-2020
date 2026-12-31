#include "MoveGestureResource.h"

#include "Engine.h"
#include "File.h"

namespace engine {

MoveGestureResource::MoveGestureResource(const Path& path) : Resource(path), m_data(NULL), m_size(0), m_unk5C(0)
{
    m_file = m_key.m_path;
}

MoveGestureResource::~MoveGestureResource()
{
    if (m_data)
        Free(m_data);
    m_data = NULL;
    m_size = 0;
    m_unk5C = 0;
}

bbool MoveGestureResource::Load()
{
    if (m_isLoaded)
        return 1;

    bbool isLoaded = 0;
    BaseFile* file = GetFileServer()->Open(m_key.m_isFile ? m_file : m_key.m_path, 2);
    if (file)
    {
        u32 size = file->GetSize();
        m_data = Allocate(size, MemoryId_FileResource);
        if (!m_data)
        {
            GetFileServer()->Close(file);
            isLoaded = 0;
        }
        m_size = 0;
        file->Read(m_data, size, &m_size);
        GetFileServer()->Close(file);
        if (m_size)
            isLoaded = 1;
    }
    else
    {
        m_data = NULL;
        m_size = 0;
        isLoaded = 1;
    }
    return isLoaded;
}

}  // namespace engine

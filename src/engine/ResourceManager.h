#ifndef ENGINE_RESOURCE_MANAGER_H
#define ENGINE_RESOURCE_MANAGER_H

#include "Archive.h"
#include "Engine.h"
#include "File.h"
#include "ObjectReference.h"
#include "Serializer.h"
#include "Template.h"

namespace engine {

// Does nothing in this version of the game
inline void ResourceManager::OnTemplateUsed(u32 id) {}

template <class T>
T* ResourceManager::GetTemplate(Path& path, const ObjectReference& user)
{
    OnTemplateUsed(T::c_id);
    bbool missing = 0;
    SharedTemplate* found = NULL;
    Path copy(path);
    {
        ScopedLock lock(this);
        Map<u32, SharedTemplate*>::Iterator i = m_templates.Find(path.GetId());
        if (i == m_templates.GetEnd())
        {
            if (!(copy == path))
                i = m_templates.Find(copy.GetId());
        }
        if (i != m_templates.GetEnd())
        {
            found = i->m_second;
            if (found->GetUnk8())
                found = NULL;
        }
        else
            missing = 1;
    }
    if (missing)
    {
        found = LoadTemplate<T>(copy);
        if (found)
        {
            if (found->GetUnk8())
                found = NULL;
            else
                InitTemplate(found);
        }
    }
    if (found)
    {
        if (!T::IsClassId(found->GetClassId()))
            return NULL;
        static_cast<T*>(found)->AddUser();
        return DynamicCast<T>(found, T::c_id);
    }
    return NULL;
}

template <class T>
T* ResourceManager::LoadTemplate(Path& path)
{
    T* x = NULL;
    if (m_unk18_0)
    {
        if (m_unk18_1)
            ReadBlock(path, x);
        else
            ReadBinary(path, x);
    }
    else
    {
        if (m_unk18_1)
            MakeBlock(path, x);
        else
            MakeEmpty(path, x);
    }
    if (x)
    {
        x->SetPath(path);
        ScopedLock lock(this);
        m_templates[path.GetId()] = x;
    }
    return x;
}

template <class T>
void ResourceManager::ReadBlock(const Path& path, T*& x)
{
    Archive archive(0);
    BlockSerializer serializer;
    Path resolved = GetFiles()->Resolve(path, 1);
    BaseFile* file = GetFileServer()->Open(resolved, FileMode_Read);
    if (!file)
        return;
    StringId id;
    u32 size = file->GetSize();
    archive.Init(size, size, 1);
    bbool read = file->Read(archive.GetData(), size);
    archive.StartReading();
    GetFileServer()->Close(file);
    if (!read)
        return;
    serializer.Init(&archive, 0, NULL);
    x = serializer.m_memory.New<T>();
    serializer.SerializeName(id);
    x->Serialize(serializer, 0x40);
    x->SetInBlock();
}

template <class T>
void ResourceManager::ReadBinary(const Path& path, T*& x)
{
    Archive archive(0);
    BinarySerializer serializer;
    Path resolved = GetFiles()->Resolve(path, 1);
    BaseFile* file = GetFileServer()->Open(resolved, FileMode_Read);
    if (!file)
        return;
    StringId id;
    u32 size = file->GetSize();
    archive.Init(size, size, 1);
    bbool read = file->Read(archive.GetData(), size);
    archive.StartReading();
    GetFileServer()->Close(file);
    if (!read)
        return;
    serializer.Init(&archive, 0, NULL);
    if (!x)
        x = new (MemoryId_Template) T;
    serializer.SerializeName(id);
    x->Serialize(serializer, 0x40);
}

// Without a file. It is written and read once, so that it is in a block too
template <class T>
void ResourceManager::MakeBlock(const Path& path, T*& x)
{
    T empty;
    BlockSerializer unused;
    Archive written(0);
    BlockSerializer serializer;
    serializer.Init(&written, 0, NULL);
    empty.Serialize(serializer, 0x80);
    serializer.Finish();
    Archive archive(written.GetData(), written.GetSize());
    serializer.Init(&archive, 0, NULL);
    x = serializer.m_memory.New<T>();
    x->Serialize(serializer, 0x40);
    x->SetInBlock();
}

template <class T>
void ResourceManager::MakeEmpty(const Path& path, T*& x)
{
}

}  // namespace engine

#endif  // ENGINE_RESOURCE_MANAGER_H
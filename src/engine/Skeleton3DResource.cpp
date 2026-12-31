#pragma inline_depth(7)
#include "ResourceTypes.h"

#include "Animation3D.h"
#include "AnimationFile.h"
#include "ArchiveVector.h"
#include "Engine.h"
#include "File.h"

namespace engine {

bbool SerializeVersion(Archive& archive, u32 version);

inline void Skeleton3D::Group::Serialize(Archive& archive)
{
    m_name.Serialize(archive);
    engine::Serialize(m_nodes, archive);
}

inline void Skeleton3D::Node::Serialize(Archive& archive)
{
    m_name.Serialize(archive);
    archive.Serialize(reinterpret_cast<u32&>(m_parent));
    m_matrix.Serialize(archive);
}

Skeleton3DResource::Skeleton3DResource(const Path& path) : Resource(path), m_unk54(0), m_data(NULL)
{
    m_unk5C = 1;
}

Skeleton3DResource::~Skeleton3DResource() { UnloadData(); }

void Skeleton3DResource::UnloadData()
{
    if (m_data)
    {
        delete m_data;
        m_data = NULL;
    }
    m_data = NULL;
}

bbool Skeleton3DResource::Load() { return Load(const_cast<u32&>(GetFiles()->GetPlatform())); }

bbool Skeleton3DResource::Load(u32& platform)
{
    Load(GetPath(), platform, 0, 1);
    OnLoaded(GetPath(), platform, 0);
    return 1;
}

bbool Skeleton3DResource::Load(const Path& path, u32& platform, bbool unk1, bbool unk2)
{
    Path cookedPath = GetFiles()->Resolve(path, platform, 1);
    m_data = new (MemoryId_Mesh) Skeleton3D;
    if (!m_data->Load(cookedPath, 1, !(c_platformWii - platform)))
        return 0;
    OnLoaded(path, platform, unk1);
    return 1;
}

void Skeleton3DResource::OnLoaded(const Path& path, u32& platform, bbool unk) {}

Skeleton3D::Skeleton3D() : m_nativeSize(0), m_native(NULL) {}

Skeleton3D::~Skeleton3D()
{
    if (m_native)
        FreeAligned(m_native);
}

bbool Skeleton3D::Load(const Path& path, bbool exists, bbool isNative)
{
    if (!exists && !GetFileServer()->Exists(path))
        return 0;
    BaseFile* file = GetFileServer()->Open(path, FileMode_Read);
    if (file)
    {
        if (!static_cast<u32>(file->GetSize()))
        {
            GetFileServer()->Close(file);
            return 0;
        }
        u32 size = file->GetSize();
        Archive archive(size, size, 1);
        file->Read(archive.GetData(), size);
        archive.StartReading();
        GetFileServer()->Close(file);
        archive.CreatePointerTable();
        Serialize(archive, isNative);
        return 1;
    }
    return 0;
}

void Skeleton3D::Serialize(Archive& archive, bbool isNative)
{
    SerializeVersion(archive, 4);
    archive.AddPointer(this);
    engine::Serialize(m_nodes, archive);
    engine::Serialize(m_groups, archive);
    archive.SerializeBytes(m_nativeSize);
    if (m_nativeSize)
    {
        if (archive.IsReading())
            m_native = static_cast<NativeData*>(AllocateAligned(m_nativeSize, 16));
        archive.SerializeBytes(m_native, m_nativeSize);
    }
}

void Skeleton3D::GetLocalMatrices(Vector<Matrix44>& matrices) const
{
    for (u32 i = 0; i < m_nodes.size(); ++i)
        matrices[i] = m_nodes[i].m_matrix;
}

void Skeleton3D::GetMatrix(s32 i, Vector<Matrix44>& matrices) const
{
    const Vector<Matrix44>& result = matrices;
    const Node& node = GetNode(i);
    if (node.m_parent == -1)
        const_cast<Matrix44&>(result[i]) = GetNode(i).m_matrix;
    else
    {
        if (!GetNode(GetNode(i).m_parent).m_isDone)
            GetMatrix(GetNode(i).m_parent, matrices);
        Multiply(const_cast<Matrix44&>(result[i]), GetNode(i).m_matrix, result[GetNode(i).m_parent]);
    }
    GetNode(i).m_isDone = 1;
}

void Skeleton3D::GetMatrices(Vector<Matrix44>& matrices) const
{
    for (u32 i = 0; i < m_nodes.size(); ++i)
        m_nodes[i].m_isDone = 0;
    for (u32 i = 0; i < m_nodes.size(); ++i)
        GetMatrix(i, matrices);
}

void Skeleton3D::ToModel(s32 i, const Vector<Matrix44>& local, Vector<Matrix44>& matrices) const
{
    const Vector<Matrix44>& result = matrices;
    if (GetNode(i).m_parent == -1)
        const_cast<Matrix44&>(result[i]) = local[i];
    else
    {
        if (!GetNode(GetNode(i).m_parent).m_isDone)
            GetMatrix(GetNode(i).m_parent, matrices);
        Multiply(const_cast<Matrix44&>(result[i]), local[i], result[GetNode(i).m_parent]);
    }
    GetNode(i).m_isDone = 1;
}

void Skeleton3D::ToModel(const Vector<Matrix44>& local, Vector<Matrix44>& matrices) const
{
    for (u32 i = 0; i < m_nodes.size(); ++i)
        m_nodes[i].m_isDone = 0;
    for (u32 i = 0; i < m_nodes.size(); ++i)
        ToModel(i, local, matrices);
}

s32 Skeleton3D::GetMatrixCount() const
{
    s32 count = m_nodes.size();
    if (m_native && m_native->m_nodeCount > count)
        count = m_native->m_nodeCount;
    return count;
}

u32 Skeleton3D::FindNode(StringId name) const
{
    for (s32 i = 0; i < s32(m_nodes.size()); ++i)
    {
        if (name == m_nodes[i].m_name)
            return i;
    }
    return -1;
}

}  // namespace engine

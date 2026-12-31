#pragma inline_depth(7)
#include "ResourceTypes.h"

#include "ArchiveVector.h"
#include "Engine.h"
#include "File.h"
#include "ModelData.h"
#include "Texture.h"

namespace engine {

bbool SerializeVersion(Archive& archive, u32 version);

Mesh3DResource::Mesh3DResource(const Path& path) : Resource(path), m_unk54(0), m_data(NULL)
{
    m_unk5C = 1;
}

Mesh3DResource::~Mesh3DResource() { UnloadData(); }

void Mesh3DResource::UnloadData()
{
    if (m_data)
    {
        delete m_data;
        m_data = NULL;
    }
    m_data = NULL;
}

bbool Mesh3DResource::Load() { return Load(const_cast<u32&>(GetFiles()->GetPlatform())); }

bbool Mesh3DResource::Load(u32& platform)
{
    Load(GetPath(), platform, 0, 1);
    OnLoaded(GetPath(), platform, 0);
    return 1;
}

#pragma inline_depth(5)
bbool Mesh3DResource::Load(const Path& path, u32& platform, bbool unk1, bbool unk2)
{
    Path cookedPath = GetFiles()->Resolve(path, platform, 1);
    m_data = new (MemoryId_Mesh) ModelData;
    if (!m_data->Load(cookedPath, 1, !(c_platformWii - platform)))
        return 0;
    OnLoaded(path, platform, unk1);
    return 1;
}
#pragma inline_depth(7)

void Mesh3DResource::OnLoaded(const Path& path, u32& platform, bbool unk)
{
    if (m_data)
    {
        m_data->SetAnimated(0);
        if (m_data->HasBones())
            m_data->SetAnimated(1);
        m_data->UpdateBounds();
    }
}

void LoadMeshMaterials(Texture* model, Mesh& mesh, const Vector<SerializedMaterial>& materials, const Vector<SerializedMaterial>& defaults)
{
    mesh.ClearMaterials();
    mesh.SetFlags(0);
    u32 count = mesh.GetPartCount();
    for (u32 i = 0; i < count; ++i)
    {
        const SerializedMaterial* material = NULL;
        u32 index = static_cast<ModelData*>(model->GetModelData())->GetMaterialIndex(i);
        if (index < materials.size())
            material = &materials[index];
        if (!material || !material->IsLoaded())
        {
            if (index < defaults.size())
                material = &defaults[index];
        }
        if (material)
            mesh.GetPart(static_cast<u16>(i)).m_unk0 = mesh.AddMaterial(*material);
    }
    if (!mesh.GetMaterialCount())
        mesh.AddMaterial(Material());
}

void UnloadMeshMaterials(Texture* model, Mesh& mesh)
{
    for (u32 i = 0, count = mesh.GetPartCount(); i < count; ++i)
        mesh.GetPart(static_cast<u16>(i)).m_unk0 = 0;
    mesh.ClearMaterials();
    mesh.SetFlags(0);
    mesh.AddMaterial(Material());
}

bbool ModelData::Load(const Path& path, bbool exists, bbool isNative)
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

void ModelData::Serialize(Archive& archive, bbool isNative)
{
    u32 count;
    u32 innerCount;
    SerializeVersion(archive, 5);
    archive.AddPointer(this);
    engine::Serialize(m_positions, archive);
    m_animatedPositions.clear();
    m_drawnPositions = &m_positions;
    engine::Serialize(m_normals, archive);
    engine::Serialize(m_texturePositions, archive);

    if (archive.IsReading())
    {
        archive.Serialize(count);
        m_parts.resize(count);
    }
    else
    {
        count = m_parts.size();
        archive.Serialize(count);
    }
    for (u32 i = 0; i < count; ++i)
    {
        archive.Serialize(m_parts[i].m_materialIndex);
        if (archive.IsReading())
        {
            archive.Serialize(innerCount);
            m_parts[i].m_triangles.resize(innerCount);
        }
        else
        {
            innerCount = m_parts[i].m_triangles.size();
            archive.Serialize(innerCount);
        }
        for (u32 j = 0; j < innerCount; ++j)
        {
            archive.Serialize(m_parts[i].m_triangles[j].m_positions[0]);
            archive.Serialize(m_parts[i].m_triangles[j].m_positions[1]);
            archive.Serialize(m_parts[i].m_triangles[j].m_positions[2]);
            archive.Serialize(m_parts[i].m_triangles[j].m_normals[0]);
            archive.Serialize(m_parts[i].m_triangles[j].m_normals[1]);
            archive.Serialize(m_parts[i].m_triangles[j].m_normals[2]);
            archive.Serialize(m_parts[i].m_triangles[j].m_texturePositions[0]);
            archive.Serialize(m_parts[i].m_triangles[j].m_texturePositions[1]);
            archive.Serialize(m_parts[i].m_triangles[j].m_texturePositions[2]);
            archive.Serialize(m_parts[i].m_triangles[j].m_vertices[0]);
            archive.Serialize(m_parts[i].m_triangles[j].m_vertices[1]);
            archive.Serialize(m_parts[i].m_triangles[j].m_vertices[2]);
        }
    }

    if (archive.IsReading())
    {
        archive.Serialize(count);
        m_vertices.resize(count);
    }
    else
    {
        count = m_vertices.size();
        archive.Serialize(count);
    }
    for (u32 i = 0; i < count; ++i)
    {
        archive.Serialize(m_vertices[i].m_position);
        archive.Serialize(m_vertices[i].m_texturePosition);
    }

    if (archive.IsReading())
    {
        archive.Serialize(count);
        m_bones.resize(count);
    }
    else
    {
        count = m_bones.size();
        archive.Serialize(count);
    }
    for (u32 i = 0; i < count; ++i)
    {
        archive.Serialize(m_bones[i].m_node);
        m_bones[i].m_name.Serialize(archive);
        m_bones[i].m_matrix.Serialize(archive);
        if (archive.IsReading())
            Invert(m_bones[i].m_inverse, m_bones[i].m_matrix);
        if (archive.IsReading())
        {
            archive.Serialize(innerCount);
            m_bones[i].m_weights.resize(innerCount);
        }
        else
        {
            innerCount = m_bones[i].m_weights.size();
            archive.Serialize(innerCount);
        }
        for (u32 j = 0; j < innerCount; ++j)
        {
            archive.Serialize(m_bones[i].m_weights[j].m_index);
            archive.Serialize(m_bones[i].m_weights[j].m_weight);
        }
    }
    if (archive.IsReading() && m_bones.size() && m_positions.size())
        InitWeights();
}

void ModelData::Clear(Mesh& mesh)
{
    mesh.DestroyBuffers(1);
    mesh.ClearPartList();
}

void ModelData::InitMesh(Mesh& mesh, bbool unk)
{
    m_unk84 = unk;
    m_isAnimated = 0;
    if (m_bones.size())
        m_isAnimated = 1;
    m_drawnPositions = &m_positions;
    CreateMesh(mesh);
}

inline Vec4 ToVec4(const Vec3& v)
{
    Vec4 from;
    from.m_x = v.m_x;
    from.m_y = v.m_y;
    from.m_z = v.m_z;
    return from;
}
inline void SetXyz(Vec3& result, Vec4 x)
{
    result.GetX() = x.m_x;
    result.GetY() = x.m_y;
    result.GetZ() = x.m_z;
}
inline void TransformPoint(Vec3& result, const Vec3& v, const Matrix44& transform)
{
    SetXyz(result, Transform(ToVec4(v), transform));
}


#pragma inline_depth(smart)
void ModelData::UpdateMesh(Mesh& mesh, f32 unk, const Vector<Matrix44>* matrices)
{
    if (!m_isAnimated)
        return;
    m_drawnPositions = &m_positions;
    if (matrices && m_bones.size())
    {
        m_animatedPositions.resize(m_positions.size());
        Vector<Matrix44> transforms;
        transforms.resize(m_bones.size());
        for (u32 i = 0; i < m_bones.size(); ++i)
        {
            const Bone& bone = m_bones[i];
            if (bone.m_node >= matrices->size())
                transforms[i] = bone.m_inverse;
            else
                Multiply(transforms[i], bone.m_inverse, (*matrices)[bone.m_node]);
        }
        const Matrix44* transform = transforms.begin().m_p;
        const Vec3* from = m_positions.begin().m_p;
        Vec3* to = m_animatedPositions.begin().m_p;
        u32 rigidCount = m_rigidPositions.size();
        if (rigidCount)
        {
            const RigidPosition* rigid = m_rigidPositions.begin().m_p;
            const RigidPosition* end = rigid + rigidCount;
            for (; rigid < end; ++rigid)
                TransformPoint(to[rigid->m_position], from[rigid->m_position], transform[rigid->m_bone]);
        }
        u32 blendedCount = m_blendedPositions.size();
        if (blendedCount)
        {
            const BlendedPosition* blended = m_blendedPositions.begin().m_p;
            const BlendedPosition* end = blended + blendedCount;
            for (; blended < end; ++blended)
            {
                Vec3 position;
                Vec3 sum;
                TransformPoint(position, from[blended->m_position], transform[blended->m_weights[0].m_index]);
                sum = blended->m_weights[0].m_weight * position;
                for (u32 i = 1; i < blended->m_count; ++i)
                {
                    TransformPoint(position, from[blended->m_position], transform[blended->m_weights[i].m_index]);
                    sum += blended->m_weights[i].m_weight * position;
                }
                to[blended->m_position] = sum;
            }
        }
        m_drawnPositions = &m_animatedPositions;
    }
    mesh.UseNextVertexBuffer();
    UpdateVertices(mesh);
}
#pragma inline_depth(7)

void ModelData::UpdateBounds()
{
    if (m_hasBounds)
        return;
    m_hasBounds = 1;
    m_min = Vec3::c_infinity;
    m_max = -m_min;
    for (u32 i = 0; i < m_positions.size(); ++i)
    {
        if (m_positions[i].m_x < m_min.m_x)
            m_min.m_x = m_positions[i].m_x;
        if (m_positions[i].m_y < m_min.m_y)
            m_min.m_y = m_positions[i].m_y;
        if (m_positions[i].m_z < m_min.m_z)
            m_min.m_z = m_positions[i].m_z;
        if (m_positions[i].m_x > m_max.m_x)
            m_max.m_x = m_positions[i].m_x;
        if (m_positions[i].m_y > m_max.m_y)
            m_max.m_y = m_positions[i].m_y;
        if (m_positions[i].m_z > m_max.m_z)
            m_max.m_z = m_positions[i].m_z;
    }
}

void ModelData::GetBounds(Box& bounds, const Matrix44& transform) const
{
    bounds.SetEmpty();
    for (u32 i = 0; i < 8; ++i)
    {
        Vec3 corner;
        corner.m_x = i & 1 ? m_max.m_x : m_min.m_x;
        corner.m_y = i & 2 ? m_max.m_y : m_min.m_y;
        corner.m_z = i & 4 ? m_max.m_z : m_min.m_z;
        Vec3 point;
        TransformPoint(point, corner, transform);
        bounds.Include(point);
    }
}

const Vec3& ModelData::GetMin() const { return m_min; }

}  // namespace engine

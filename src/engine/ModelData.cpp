#include "ModelData.h"

#include "Engine.h"
#include "VertexBuffer.h"

namespace engine {

// Values in the format of a vertex buffer
static const u32 c_formatWithBones = 0x30007;

// A vertex that is moved by the graphics code
struct BoneVertex {
    Vec3 m_position;
    ColorInteger m_color;
    u32 m_weights;  // 8 bits for each bone
    u32 m_bones;
    Vec2 m_texturePosition;
};

// Sets the values that aren't used
static inline void ClearFormat(Mesh::VertexFormat& x)
{
    x.m_count = 0;
    x.m_format = 0;
    x.m_size = 0;
    x.m_bufferCount = 0;
    x.m_unk10 = 6;
}

static inline void ClearFormat(Mesh::IndexFormat& x)
{
    x.m_count = 0;
    x.m_unk4 = 0;
    x.m_unk8 = 0;
    x.m_unkC = 0;
}

void ModelData::GetWeights(Vector<PositionWeights>& weights) const
{
    weights.resize(m_positions.size());
    for (u32 i = 0; i < weights.size(); ++i)
        weights[i].m_position = i;
    for (u32 i = 0; i < m_bones.size(); ++i)
    {
        Weight weight;
        weight.m_index = i;
        const Weight* from = m_bones[i].m_weights.begin();
        const Weight* end = from + m_bones[i].m_weights.size();
        for (; from < end; ++from)
        {
            weight.m_weight = from->m_weight;
            weights[from->m_index].m_weights.push_back(weight);
        }
    }
}

// Puts the last weight in the place of the removed one
static inline void RemoveWeight(Vector<ModelData::Weight>& weights, u32 i)
{
    weights[i] = weights[weights.size() - 1];
    weights.pop_back();
}

void ModelData::LimitWeights(Vector<PositionWeights>& weights) const
{
    for (u32 i = 0; i < weights.size(); ++i)
    {
        while (weights[i].m_weights.size() >= 4)
        {
            u32 smallest = 0;
            f32 weight = weights[i].m_weights.GetAt(0).m_weight;
            for (u32 j = 1; j < weights[i].m_weights.size(); ++j)
            {
                if (!(weights[i].m_weights.GetAt(j).m_weight >= weight))
                {
                    weight = weights[i].m_weights.GetAt(j).m_weight;
                    smallest = j;
                }
            }
            RemoveWeight(weights[i].m_weights, smallest);
        }
    }
}

void ModelData::NormalizeWeights(Vector<PositionWeights>& weights) const
{
    for (u32 i = 0; i < weights.size(); ++i)
    {
        f32 sum = 0.0f;
        for (u32 j = 0; j < weights[i].m_weights.size(); ++j)
            sum += weights[i].m_weights[j].m_weight;
        for (u32 j = 0; j < weights[i].m_weights.size(); ++j)
            weights[i].m_weights[j].m_weight /= sum;
    }
}

void ModelData::SetWeights(const Vector<PositionWeights>& weights)
{
    m_rigidPositions.clear();
    m_blendedPositions.clear();
    for (u32 i = 0; i < weights.size(); ++i)
    {
        u32 count = weights[i].m_weights.size();
        if (count == 0)
            continue;
        if (count == 1)
        {
            RigidPosition position;
            position.m_position = i;
            position.m_bone = weights[i].m_weights[0].m_index;
            m_rigidPositions.push_back(position);
        }
        else
        {
            BlendedPosition position;
            position.m_position = i;
            position.m_count = count;
            if (count > 4)
                position.m_count = 4;
            for (u32 j = 0; j < position.m_count; ++j)
            {
                position.m_weights[j].m_index = weights[i].m_weights[j].m_index;
                position.m_weights[j].m_weight = weights[i].m_weights[j].m_weight;
            }
            m_blendedPositions.push_back(position);
        }
    }
}

// Removes the ones that make no visible difference
static inline void RemoveSmallWeights(Vector<ModelData::PositionWeights>& weights)
{
    for (u32 i = 0; i < weights.size(); ++i)
    {
        for (u32 j = 0; j < weights[i].m_weights.size();)
        {
            if (weights[i].m_weights[j].m_weight > 0.01f)
                ++j;
            else
                RemoveWeight(weights[i].m_weights, j);
        }
    }
}

void ModelData::InitWeights()
{
    Vector<PositionWeights> weights;
    m_nodeCount = 0;
    for (u32 i = 0; i < m_bones.size(); ++i)
    {
        u32 count = m_bones[i].m_node + 1;
        if (count > m_nodeCount)
            m_nodeCount = count;
    }
    m_boneNodes.resize(m_bones.size());
    for (u32 i = 0; i < m_bones.size(); ++i)
        m_boneNodes[i] = m_bones[i].m_node;
    GetWeights(weights);
    LimitWeights(weights);
    RemoveSmallWeights(weights);
    NormalizeWeights(weights);
    SetWeights(weights);
}

void ModelData::CreateMesh(Mesh& mesh)
{
    Clear(mesh);
    if (m_positions.size() == 0 || m_parts.size() == 0)
        return;
    u32 triangleCount = 0;
    for (u32 i = 0; i < m_parts.size(); ++i)
        triangleCount += m_parts[i].m_triangles.size();
    mesh.SetTransform(Matrix44::MakeIdentity());
    while (mesh.GetPartCount() < m_parts.size())
        mesh.AddPart(static_cast<u16>(0));
    bbool hasBones = m_bones.size() != 0;
    MeshKey key;
    key.m_owner = this;
    key.m_index = 0;
    key.m_type = 3;
    if (hasBones)
        key = MeshKey();
    Mesh::VertexFormat vertices;
    ClearFormat(vertices);
    vertices.m_count = m_vertices.size();
    vertices.m_format = 7;
    vertices.m_size = sizeof(MeshVertex);
    vertices.m_bufferCount = hasBones != 0;
    vertices.m_unk10 = 7;
    Mesh::IndexFormat indices;
    ClearFormat(indices);
    indices.m_count = triangleCount * 3;
    if (!mesh.CreateBuffers(key, vertices, indices))
    {
        WriteIndices(mesh);
        if (vertices.m_format == c_formatWithBones)
            WriteBoneVertices(mesh);
        else
            WriteVertices(mesh);
        mesh.Upload();
    }
    u16 first = 0;
    for (u32 i = 0; i < m_parts.size(); ++i)
    {
        MeshPart& part = mesh.GetPart(static_cast<u16>(i));
        part.m_first = first;
        part.m_count = m_parts[i].m_triangles.size() * 3;
        first += part.m_count;
    }
}

void ModelData::WriteIndices(Mesh& mesh)
{
    u16* data = NULL;
    mesh.LockIndices(data);
    if (!data)
        return;
    for (u32 i = 0; i < m_parts.size(); ++i)
    {
        u32 count = m_parts[i].m_triangles.size();
        for (u32 j = 0; j < count; ++j)
        {
            const Vector<Triangle>& triangles = m_parts[i].m_triangles;
            const Triangle& triangle = triangles[j];
            *data = triangle.m_vertices[0];
            ++data;
            *data = triangle.m_vertices[1];
            ++data;
            *data = triangle.m_vertices[2];
            ++data;
        }
    }
    mesh.UnlockIndices();
}

void ModelData::WriteBoneVertices(Mesh& mesh)
{
    void* data = NULL;
    mesh.LockVertices(data);
    if (!data)
        return;
    for (u32 i = 0; i < m_vertices.size(); ++i)
    {
        const Vertex& vertex = m_vertices[i];
        static_cast<BoneVertex*>(data)[i].m_position = (*m_drawnPositions)[vertex.m_position];
        static_cast<BoneVertex*>(data)[i].m_color = ColorInteger(0xFFFFFFFF);
        Vec2& texturePosition = static_cast<BoneVertex*>(data)[i].m_texturePosition;
        texturePosition = m_texturePositions[vertex.m_texturePosition];
        const BlendedPosition& blended = m_blendedPositions[vertex.m_position];
        if (blended.m_count == 1)
        {
            BoneVertex& to = static_cast<BoneVertex*>(data)[i];
            u32 firstBone = blended.m_weights[0].m_index;
            to.m_bones = static_cast<u8>(firstBone);
            to.m_weights = static_cast<u8>(255);
        }
        else if (blended.m_count == 2)
        {
            BoneVertex& to = static_cast<BoneVertex*>(data)[i];
            s32 second = blended.m_weights[1].m_weight * 255.0f;
            u32 firstBone = blended.m_weights[0].m_index;
            u32 secondBone = blended.m_weights[1].m_index;
            to.m_bones = static_cast<u8>(firstBone);
            to.m_bones |= static_cast<u8>(secondBone) << 8;
            to.m_weights = static_cast<u8>(255 - second);
            to.m_weights |= static_cast<u8>(second) << 8;
        }
        else if (blended.m_count == 3)
        {
            BoneVertex& to = static_cast<BoneVertex*>(data)[i];
            s32 second = blended.m_weights[1].m_weight * 255.0f;
            s32 third = blended.m_weights[2].m_weight * 255.0f;
            u32 firstBone = blended.m_weights[0].m_index;
            u32 secondBone = blended.m_weights[1].m_index;
            u32 thirdBone = blended.m_weights[2].m_index;
            to.m_bones = static_cast<u8>(firstBone);
            to.m_bones |= static_cast<u8>(secondBone) << 8;
            to.m_bones |= static_cast<u8>(thirdBone) << 16;
            to.m_weights = static_cast<u8>(255 - second - third);
            to.m_weights |= static_cast<u8>(second) << 8;
            to.m_weights |= static_cast<u8>(third) << 16;
        }
        else if (blended.m_count == 4)
        {
            BoneVertex& to = static_cast<BoneVertex*>(data)[i];
            s32 second = blended.m_weights[1].m_weight * 255.0f;
            s32 third = blended.m_weights[2].m_weight * 255.0f;
            s32 fourth = blended.m_weights[3].m_weight * 255.0f;
            u32 firstBone = blended.m_weights[0].m_index;
            u32 secondBone = blended.m_weights[1].m_index;
            u32 thirdBone = blended.m_weights[2].m_index;
            u32 fourthBone = blended.m_weights[3].m_index;
            to.m_bones = static_cast<u8>(firstBone);
            to.m_bones |= static_cast<u8>(secondBone) << 8;
            to.m_bones |= static_cast<u8>(thirdBone) << 16;
            to.m_bones |= static_cast<u8>(fourthBone) << 24;
            to.m_weights = static_cast<u8>(255 - second - third - fourth);
            to.m_weights |= static_cast<u8>(second) << 8;
            to.m_weights |= static_cast<u8>(third) << 16;
            to.m_weights |= static_cast<u8>(fourth) << 24;
        }
    }
    mesh.UnlockVertices();
}

void ModelData::WriteVertices(Mesh& mesh)
{
    void* data = NULL;
    mesh.LockVertices(data);
    if (!data)
        return;
    for (u32 i = 0; i < m_vertices.size(); ++i)
    {
        const Vertex& vertex = m_vertices[i];
        static_cast<MeshVertex*>(data)[i].m_position = (*m_drawnPositions)[vertex.m_position];
        static_cast<MeshVertex*>(data)[i].m_color = ColorInteger(0xFFFFFFFF);
        Vec2& texturePosition = static_cast<MeshVertex*>(data)[i].m_texturePosition;
        texturePosition = m_texturePositions[vertex.m_texturePosition];
    }
    mesh.UnlockVertices();
}

void ModelData::UpdateVertices(Mesh& mesh) const
{
    if (!m_isAnimated)
        return;
    const VertexBuffer* buffer = mesh.GetVertexBuffer();
    if (!buffer || !buffer->GetCount())
        return;
    if (mesh.GetVertexBuffer()->GetFormat() == c_formatWithBones)
        UpdateBonePositions(mesh);
    else
        UpdatePositions(mesh);
}

void ModelData::UpdatePositions(Mesh& mesh) const
{
    void* data = NULL;
    mesh.LockVertices(data);
    if (!data)
        return;
    const Vec3* positions = m_drawnPositions->begin();
    const Vertex* vertices = m_vertices.begin();
    for (u32 i = 0; i < m_vertices.size(); ++i)
        static_cast<MeshVertex*>(data)[i].m_position = positions[vertices[i].m_position];
    mesh.UnlockVertices();
}

void ModelData::UpdateBonePositions(Mesh& mesh) const
{
    void* data = NULL;
    mesh.LockVertices(data);
    if (!data)
        return;
    const Vec3* positions = m_drawnPositions->begin();
    const Vertex* vertices = m_vertices.begin();
    for (u32 i = 0; i < m_vertices.size(); ++i)
        static_cast<BoneVertex*>(data)[i].m_position = positions[vertices[i].m_position];
    mesh.UnlockVertices();
}

}  // namespace engine

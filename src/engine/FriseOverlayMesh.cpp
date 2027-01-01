#include "Frise.h"

namespace engine {

// The mesh over the other ones. Its vertices have the number of one of a few
// waves, so that the graphics chip can move them

void Frise::Unk293FD4()
{
    FriseOverlayMesh* mesh = m_overlayMesh;
    if (!mesh)
        return;
    mesh->m_mesh.DestroyBuffers(3);
    mesh->m_mesh.DestroyWaves();
    delete m_overlayMesh;
    m_overlayMesh = NULL;
}

void Frise::Unk294068()
{
    u32 vertexCount = m_geometry.m_overlayVertices.size();
    u32 indexCount = m_geometry.m_overlayIndices.m_indices.size();
    FriseConfig* config = GetConfig();
    m_overlayMesh->m_mesh.CreateWaves();
    Mesh& mesh = m_overlayMesh->m_mesh;
    Mesh::VertexFormat vertices;
    vertices.m_count = vertexCount;
    vertices.m_format = 0x17;
    vertices.m_size = sizeof(SerializedVertexIndex);
    vertices.m_bufferCount = 0;
    vertices.m_unk10 = 0xA;
    Mesh::IndexFormat indices;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    indices.m_count = indexCount;
    MeshKey key;
    mesh.CreateBuffers(key, vertices, indices);
    void* data = NULL;
    mesh.LockVertices(data);
    CopyMemory(data, &m_geometry.m_overlayVertices[0], vertexCount * sizeof(SerializedVertexIndex));
    mesh.UnlockVertices();
    u16* to;
    mesh.LockIndices(to);
    CopyMemory(to, &m_geometry.m_overlayIndices.m_indices[0], indexCount * sizeof(u16));
    mesh.UnlockIndices();
    AddPart(mesh, config->m_textures[m_geometry.m_overlayIndices.m_material]);
    mesh.GetPartMaterial(0).SetUnkA8(6);
    MeshPart& part = mesh.GetPart(0);
    part.m_first = 0;
    part.m_count = indexCount;
}

// Makes the mesh from the vertices, and finds its size
void Frise::Unk2941A8(u32 texture)
{
    u32 count = m_geometry.m_overlayVertices.size();
    if (count < 3)
    {
        m_geometry.m_overlayVertices.clear();
        m_geometry.m_overlayIndices.m_indices.clear();
        return;
    }
    if (m_geometry.m_overlayIndices.m_indices.size() < 3)
    {
        m_geometry.m_overlayVertices.clear();
        m_geometry.m_overlayIndices.m_indices.clear();
        return;
    }
    m_geometry.m_overlayIndices.m_material = texture;
    m_overlayMesh = new (MemoryId_Frise) FriseOverlayMesh;
    Unk294068();
    m_overlayMesh->m_localBounds.SetPoint(*reinterpret_cast<Vec2*>(&m_geometry.m_overlayVertices[0].m_position));
    for (u32 i = 1; i < count; ++i)
        m_overlayMesh->m_localBounds.Add(*reinterpret_cast<Vec2*>(&m_geometry.m_overlayVertices[i].m_position));
    AddWaveSize(m_overlayMesh->m_localBounds);
}

static inline void SetVertex(SerializedVertexIndex& vertex, const Vec2& position, const Vec2& texturePosition, u32 color, u32 wave)
{
    vertex.m_position.m_x = position.m_x;
    vertex.m_position.m_y = position.m_y;
    vertex.m_position.m_z = 0.0f;
    vertex.m_color = ColorInteger(color);
    vertex.m_index = wave;
    vertex.m_texturePosition = texturePosition;
}

// Two triangles. Only the second and the last corner move
void Frise::AddOverlayQuad(const Vec2* positions, const Vec2* texturePositions, const u32* colors, u8 wave)
{
    Vector<SerializedVertexIndex>& vertices = m_geometry.m_overlayVertices;
    u16 low = vertices.size();
    u16 high = low + 1;
    vertices.resize(low + 4);
    SetVertex(vertices[low], positions[0], texturePositions[0], colors[0], 0);
    SetVertex(vertices[high], positions[1], texturePositions[1], colors[1], wave);
    SetVertex(vertices[low + 2], positions[2], texturePositions[2], colors[2], 0);
    SetVertex(vertices[high + 2], positions[3], texturePositions[3], colors[3], wave);
    Vector<u16>& indices = m_geometry.m_overlayIndices.m_indices;
    indices.push_back(low);
    indices.push_back(high);
    indices.push_back(low + 2);
    indices.push_back(high);
    indices.push_back(high + 2);
    indices.push_back(low + 2);
}

// Where the waves are now
void Frise::Unk294890(const FriseConfig::Wave& wave)
{
    MeshWaves waves;
    f32 time = m_unkA0 * wave.m_unk0 + m_unk12C;
    f32 number = 0.0f;
    for (u32 i = 0; i < 8; ++i)
    {
        f32 position = wave.m_unk20 * number + time;
        f32 x = wave.m_unk18 * Cos(position * wave.m_unk8 + wave.m_unk10 * number);
        f32 y = wave.m_unk1C * Sin(position * wave.m_unkC + wave.m_unk14 * number);
        waves.m_offsets[s32(i)].m_x = x * m_overlayMesh->m_unkA8 - y * m_overlayMesh->m_unkAC;
        waves.m_offsets[s32(i)].m_y = x * m_overlayMesh->m_unkAC + y * m_overlayMesh->m_unkA8;
        number += 1.0f;
    }
    m_overlayMesh->m_mesh.SetWaves(waves);
}

}  // namespace engine

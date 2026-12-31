#include "QuadList.h"

#include "Engine.h"
#include "GfxAdapter.h"
#include "Texture.h"

namespace engine {

QuadList::QuadList() : m_capacity(0) {}

inline void QuadList::CreateBuffers()
{
    m_mesh.DestroyBuffers(1);
    MeshKey key;
    Mesh::VertexFormat vertices;
    vertices.m_count = 0;
    vertices.m_format = 0;
    vertices.m_size = 0;
    vertices.m_bufferCount = 0;
    vertices.m_unk10 = 6;
    vertices.m_count = m_capacity * 4;
    vertices.m_format = 7;
    vertices.m_size = sizeof(MeshVertex);
    vertices.m_bufferCount = 2;
    vertices.m_unk10 = 6;
    Mesh::IndexFormat indices;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    indices.m_count = m_capacity * 6;
    indices.m_unk4 = 1;
    m_mesh.CreateBuffers(key, vertices, indices);
}

void QuadList::Init(const Material& material, u32 capacity)
{
    m_capacity = capacity;
    CreateBuffers();
    m_mesh.AddPart(material);
}

bbool QuadList::GetTextureCorners(u32 frame, Vec2* corners)
{
    if (!IsReady())
        return 0;
    Texture* texture = GetTexture();
    if (texture->NeedsUnk2D877C())
        texture->Unk2D877C();
    const TextureAtlas* atlas = texture->GetAtlas();
    if (!atlas)
    {
        // The whole texture without half a pixel at the sides
        f32 x = 0.5f / f32(texture->GetWidth());
        f32 y = 0.5f / f32(texture->GetHeight());
        Vec2 topLeft(x, y);
        Vec2 bottomRight(1.0f - x, 1.0f - y);
        Vec2 bottomLeft(x, 1.0f - y);
        Vec2 topRight(1.0f - x, y);
        corners[0] = topLeft;
        corners[1] = bottomLeft;
        corners[2] = bottomRight;
        corners[3] = topRight;
    }
    else
        atlas->GetCorners(frame, corners);
    return 1;
}

static inline void SetVertex(MeshVertex& vertex, f32 x, f32 y, f32 z, const Vec2& texturePosition, u32 color)
{
    vertex.m_position.m_x = x;
    vertex.m_position.m_y = y;
    vertex.m_position.m_z = z;
    register const Vec2* from = &texturePosition;
    register Vec2* to = &vertex.m_texturePosition;
    register FloatPair value;
    asm
    {
        psq_l value, 0(from), 0, 0
        psq_st value, 0(to), 0, 0
    }
    reinterpret_cast<u32&>(vertex.m_color) = color;
}

void QuadList::Add(u32 frame, const Vec2& topLeft, const Vec2& bottomLeft, const Vec2& bottomRight, const Vec2& topRight, u32 color, f32 depth)
{
    if (m_capacity <= m_vertices.GetSize() / 4)
        return;
    Vec2 corners[4];
    if (!GetTextureCorners(frame, corners))
        return;
    if (m_vertices.GetSize() + 4 > m_vertices.GetCapacity())
        m_vertices.Reserve(m_vertices.GetSize() * 2 + 4);
    m_vertices.Resize(m_vertices.GetSize() + 4);
    MeshVertex* vertices = &m_vertices[m_vertices.GetSize() - 4];
    SetVertex(vertices[0], topLeft.m_x, topLeft.m_y, depth, corners[0], color);
    SetVertex(vertices[3], bottomLeft.m_x, bottomLeft.m_y, depth, corners[1], color);
    SetVertex(vertices[2], bottomRight.m_x, bottomRight.m_y, depth, corners[2], color);
    SetVertex(vertices[1], topRight.m_x, topRight.m_y, depth, corners[3], color);
}

void QuadList::Draw(void* view, f32 depth, const ObjectReference& owner, RenderWorld* world)
{
    u32 count = m_vertices.GetSize();
    if (!count)
        return;
    if (GetGfx()->IsDeviceLost())
    {
        m_vertices.Clear();
        return;
    }
    CreateBuffers();
    m_mesh.SetParameters(m_parameters);
    m_mesh.UseNextVertexBuffer();
    void* data = NULL;
    m_mesh.LockVertices(data);
    if (data)
    {
        CopyMemory(data, m_vertices.GetData(), count * sizeof(MeshVertex));
        m_mesh.UnlockVertices();
        m_mesh.GetPart(0).m_count = count / 4 * 6;
        Matrix44& transform = m_mesh.GetTransform();
        Vec4 position;
        position.m_x = transform[3].m_x;
        position.m_y = transform[3].m_y;
        position.m_w = transform[3].m_w;
        position.m_z = depth;
        transform[3] = MakeVec4(position.m_x, position.m_y, position.m_z, position.m_w);
        GetGfx()->m_worlds.AddMesh(view, &m_mesh, depth, owner, world);
    }
    m_vertices.Clear();
}

bbool QuadList::IsReady()
{
    if (!m_mesh.GetMaterialCount())
        return 0;
    Texture* texture = GetTexture();
    if (!texture || !texture->IsLoaded())
        return 0;
    return 1;
}

u32 QuadList::GetFrameCount()
{
    Texture* texture = GetTexture();
    if (!texture || !texture->IsLoaded())
        return -1;
    if (texture->NeedsUnk2D877C())
        texture->Unk2D877C();
    const TextureAtlas* atlas = texture->GetAtlas();
    if (!atlas)
        return 1;
    return atlas->GetCount();
}

QuadList::~QuadList()
{
    m_mesh.DestroyBuffers(1);
    m_mesh.ClearParts();
    m_mesh.SetFlags(0);
}

}  // namespace engine

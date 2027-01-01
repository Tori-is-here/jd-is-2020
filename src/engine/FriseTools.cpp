#include "Frise.h"

namespace engine {

// What the other files of friezes have in common: colors, pictures at the ends
// and the steps after the meshes were made

// The high side is as visible as the texture says
void Frise::GetColors(FriseConfig::Texture& texture, u32& high, u32& low)
{
    low = texture.m_color;
    high = (texture.m_color & ~0xFF) | texture.m_unk69;
}

// The same for both ends. If the line isn't a loop, it can fade out at its end
void Frise::Unk28FB64(FriseConfig::Texture& texture, u32& startHigh, u32& startLow, u32& endHigh, u32& endLow, bbool unk)
{
    startLow = texture.m_color;
    startHigh = (texture.m_color & ~0xFF) | texture.m_unk69;
    if (m_points.IsLoop() && !unk)
    {
        endLow = startLow;
        endHigh = startHigh;
        return;
    }
    endLow = (texture.m_color & ~0xFF) | texture.m_unk68;
    u8 alpha;
    if (texture.m_colorParts[3] == texture.m_unk69)
        alpha = texture.m_unk68;
    else if (texture.m_unk68 == texture.m_colorParts[3])
        alpha = texture.m_unk69;
    else
        alpha = 0.5f * (texture.m_unk68 + texture.m_unk69);
    endHigh = (texture.m_color & ~0xFF) | alpha;
}

// Starts a part of a mesh with this texture
void Frise::AddPart(Mesh& mesh, FriseConfig::Texture& texture)
{
    const Material& source = texture.m_material;
    u16 part = mesh.AddPart(source);
    if (m_shader)
        mesh.GetPartMaterial(part).SetShader(m_shader);
    Material& material = mesh.GetPartMaterial(part);
    if (0.0f != texture.m_speed.m_x || 0.0f != texture.m_speed.m_y)
        material.GetMovement(0).SetSpeed(texture.m_speed);
    if (0.0f != texture.m_angularSpeed)
        material.GetMovement(0).SetAngularSpeed(texture.m_angularSpeed);
    if (texture.m_hasSecondLayer)
    {
        Material& second = mesh.GetPartMaterial(part);
        second.GetMovement(1).SetScale(texture.m_secondScale);
        if (0.0f != texture.m_secondSpeed.m_x || 0.0f != texture.m_secondSpeed.m_y)
            second.GetMovement(1).SetSpeed(texture.m_secondSpeed);
        if (0.0f != texture.m_secondAngularSpeed)
            second.GetMovement(1).SetAngularSpeed(texture.m_secondAngularSpeed);
    }
}

// The corners of the picture before the line, and their depths
void Frise::GetStartQuad(FriseConfig* config, const FriseEdge& edge, Vec2* positions, f32 height, bbool isOnly, f32 length, f32* depths) const
{
    positions[0] = edge.m_startLow - edge.m_direction * length;
    positions[1] = edge.m_startHigh - edge.m_direction * length;
    if (isOnly)
    {
        positions[2] = edge.m_position - edge.m_normal * config->m_origin * height;
        positions[3] = positions[2] + edge.m_normal * height;
    }
    else
    {
        positions[2] = edge.m_startLow;
        positions[3] = edge.m_startHigh;
    }
    depths[0] = config->m_unkEC;
    depths[1] = config->m_unkEC;
    depths[2] = 0.0f;
    depths[3] = 0.0f;
}

// The same for the one after the line
void Frise::GetEndQuad(FriseConfig* config, const FriseEdge& edge, Vec2* positions, f32 height, bbool isOnly, f32 length, f32* depths) const
{
    if (isOnly)
    {
        Vec2 up = edge.m_normal * height;
        positions[0] = edge.m_position - edge.m_normal * config->m_origin * height;
        positions[1] = positions[0] + up;
        positions[2] = edge.m_position + edge.m_direction * length - edge.m_normal * config->m_origin * edge.m_endSize;
        positions[3] = positions[2] + edge.m_normal * edge.m_endSize;
    }
    else
    {
        positions[0] = edge.m_endLow;
        positions[1] = edge.m_endHigh;
        positions[2] = edge.m_endLow + edge.m_direction * length;
        positions[3] = edge.m_endHigh + edge.m_direction * length;
    }
    depths[0] = 0.0f;
    depths[1] = 0.0f;
    depths[2] = config->m_unkF0;
    depths[3] = config->m_unkF0;
}

void Frise::GetStartColors(u32* colors, u32 low, u32 high, u32 endLow, u32 endHigh) const
{
    colors[0] = endLow;
    colors[1] = endHigh;
    colors[2] = low;
    colors[3] = high;
}

void Frise::GetEndColors(u32* colors, u32 low, u32 high, u32 endLow, u32 endHigh) const
{
    colors[0] = low;
    colors[1] = high;
    colors[2] = endLow;
    colors[3] = endHigh;
}

// Points with the depth of their side
void Frise::GetStartLow(const FriseEdge& edge, Vec3& position)
{
    position.m_x = edge.m_startLow.m_x;
    position.m_y = edge.m_startLow.m_y;
    position.m_z = m_builder->m_unk28;
}

void Frise::GetStartHigh(const FriseEdge& edge, Vec3& position)
{
    position.m_x = edge.m_startHigh.m_x;
    position.m_y = edge.m_startHigh.m_y;
    position.m_z = m_builder->m_unk24;
}

void Frise::GetEndLow(const FriseEdge& edge, Vec3& position)
{
    position.m_x = edge.m_endLow.m_x;
    position.m_y = edge.m_endLow.m_y;
    position.m_z = m_builder->m_unk28;
}

void Frise::GetEndHigh(const FriseEdge& edge, Vec3& position)
{
    position.m_x = edge.m_endHigh.m_x;
    position.m_y = edge.m_endHigh.m_y;
    position.m_z = m_builder->m_unk24;
}

void Frise::GetHigh(const Vec2& x, Vec3& position)
{
    position.m_x = x.m_x;
    position.m_y = x.m_y;
    position.m_z = m_builder->m_unk24;
}

void Frise::GetLow(const Vec2& x, Vec3& position)
{
    position.m_x = x.m_x;
    position.m_y = x.m_y;
    position.m_z = m_builder->m_unk28;
}

void Frise::GetPosition(const Vec2& x, Vec3& position, f32 depth)
{
    position.m_x = x.m_x;
    position.m_y = x.m_y;
    position.m_z = depth;
}

static inline f32 Scale(f32 x, f32 scale) { return x * scale; }
static inline f32 GetAlpha(u32 x) { return Scale(x & 0xFF, 1.0f / 255.0f); }

// Which triangles look better depends on the side that is more visible. No
// change if both are the same
void Frise::CompareColors(bbool& isLess, u32 a, u32 b)
{
    f32 first = GetAlpha(a);
    f32 second = GetAlpha(b);
    if (first != second)
    {
        if (first < second)
            isLess = 1;
        else
            isLess = 0;
    }
}

void Frise::MoveMeshes(const Vec2Triple& transform)
{
    Matrix44 matrix;
    GetTransform(matrix);
    if (m_stillMesh)
    {
        m_stillMesh->m_mesh.SetTransform(matrix);
        MoveMeshBounds(matrix, m_stillMesh->m_localBounds, m_stillMesh->m_bounds, transform);
    }
    if (m_movingMesh)
    {
        m_movingMesh->m_mesh.SetTransform(matrix);
        MoveMeshBounds(matrix, m_movingMesh->m_localBounds, m_movingMesh->m_bounds, transform);
    }
    if (m_overlayMesh)
    {
        m_overlayMesh->m_mesh.SetTransform(matrix);
        MoveMeshBounds(matrix, m_overlayMesh->m_localBounds, m_overlayMesh->m_bounds, transform);
    }
}

// The shader can move the vertices this far
void Frise::AddWaveSize(Aabb& bounds)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    f32 x = AbsSingle(config->m_wave.m_unk18);
    f32 y = AbsSingle(config->m_wave.m_unk1C);
    f32 size = Max(x, y);
    bounds.Extend(Vec2(size, size));
}

// Tilts the frieze: the depth changes evenly from the first point to the last
void Frise::Unk2903B8(FriseConfig* config)
{
    if (0.0f == config->m_unkE4 && 0.0f == config->m_unkE8)
        return;
    if (m_points.IsLoop())
        return;
    u32 count = m_points.GetSize();
    if (count < 2 || m_builder->m_unk34_6)
        return;
    Vec2 start = m_points.GetPosition(0);
    Vec2 direction = SubtractPairs(m_points.GetPosition(count - 1), start);
    f32 length = SquareRoot(GetSquaredLength(direction));
    if (length < 0.00001f)
        return;
    direction.Normalize();
    f32 inverse = 1.0f / length;
    f32 range = config->m_unkE8 - config->m_unkE4;
    for (u32 i = 0, size = m_geometry.m_stillVertices.size(); i < size; ++i)
    {
        SerializedVertex& vertex = m_geometry.m_stillVertices[i];
        Vec2 offset(vertex.m_position.m_x - start.m_x, vertex.m_position.m_y - start.m_y);
        vertex.m_position.m_z += Clamp(inverse * Dot(offset, direction), 0.0f, 1.0f) * range + config->m_unkE4;
    }
    for (u32 i = 0, size = m_geometry.m_movingVertices.size(); i < size; ++i)
    {
        SerializedVertexDetail& vertex = m_geometry.m_movingVertices[i];
        Vec2 offset(vertex.m_position.m_x - start.m_x, vertex.m_position.m_y - start.m_y);
        vertex.m_position.m_z += Clamp(inverse * Dot(offset, direction), 0.0f, 1.0f) * range + config->m_unkE4;
    }
}

// Only the textures that have triangles get a part of the mesh
void Frise::RemoveEmpty(Vector<FriseIndices>& lists)
{
    for (s32 i = lists.size() - 1; i >= 0; --i)
    {
        FriseIndices& list = lists[i];
        if (list.m_indices.size() < 3)
            lists.EraseIndex(i);
        else
            list.m_material = i;
    }
}

}  // namespace engine

#include "Frise.h"

#include "Triangulate.h"

namespace engine {

inline Vec2 GetShapeCenter(const TextureShape& shape, u32 count)
{
    Aabb shapeBounds(shape[0]);
    for (u32 i = 1; i < count; ++i)
        shapeBounds.AddPoint(shape[i]);
    return 0.5f * (shapeBounds.GetMin() + shapeBounds.GetMax());
}

// A frieze that looks like a part of its texture: a polygon, or a strip along
// the line
void Frise::Unk2819F8(FriseEdges& edges, FriseEdgeRuns& runs, u32& unk)
{
    FriseConfig* config = GetConfig();
    if (!config || !config->m_textures.size())
        return;
    s32 texture = FindTexture(config);
    if (texture == -1)
        return;
    const TextureShape* shape = NULL;
    const ShapeDetail* detail = NULL;
    FindShape(config->m_textures[texture], shape, detail);
    if (!shape)
        return;
    u32 count = shape->size();
    if (!count)
        return;
    if (count == 2)
        MakeStrip(config, shape, edges, runs);
    else if (detail && detail->m_triangles.size())
        AddShape(shape, detail, texture);
    else
        AddPolygon(shape, detail, texture);
}

// How far from the line a position in the shape is. Its sides are at the
// depths of the config
inline f32 GetShapeDepth(const FriseConfig* config, const Vec2& depths, const Vec2& position, const Vec2& min, const Vec2& scale)
{
    Vec2 size = depths;
    Vec2 offset = position - min;
    return size.m_y * (offset.m_y * scale.m_y) + (config->m_unkE0 + (size.m_x * (offset.m_x * scale.m_x) + config->m_unkE4));
}

void Frise::AddShape(const TextureShape* shape, const ShapeDetail* detail, s32 texture)
{
    m_builder->m_unk34_6 = 1;
    u32 count = shape->size();
    Vec2 center = GetShapeCenter(*shape, count);
    Aabb bounds;
    Vector<Vec2> positions;
    positions.resize(count);
    for (u32 i = 0; i < count; ++i)
    {
        Vec2& position = positions[i];
        const Vec2& point = (*shape)[i];
        position.m_x = (point.m_x - center.m_x) * m_builder->m_unk1C.m_y;
        position.m_y = (center.m_y - point.m_y) * m_builder->m_unk1C.m_x;
        if (i == 0)
            bounds.SetPoint(position);
        else
            bounds.Add(position);
    }

    const FriseConfig* config = GetConfig();
    u32 color = config->m_textures[texture].m_color;
    Vec2 depths(config->m_unkE8 - config->m_unkE4, config->m_unkDC - config->m_unkE0);
    Vec2 scale(Vec2::c_zero);
    f32 width = bounds.GetWidth();
    if (width > 0.00001f)
        scale.m_x = 1.0f / width;
    f32 height = bounds.GetHeight();
    if (height > 0.00001f)
        scale.m_y = 1.0f / height;
    bbool hasPoints = detail->HasPoints();
    Vector<u16>* indices;
    if (m_builder->m_unk34_5)
    {
        indices = &m_geometry.m_movingIndices[u32(texture)].m_indices;
        f32 angle = GetWaveAngle(config);
        Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
        vertices.resize(count);
        for (u32 i = 0; i < count; ++i)
        {
            SerializedVertexDetail& vertex = vertices[i];
            const Vec2& position = positions[i];
            vertex.m_position.m_x = position.m_x;
            vertex.m_position.m_y = position.m_y;
            vertex.m_position.m_z = GetShapeDepth(config, depths, position, bounds.GetMin(), scale);
            vertex.m_color = ColorInteger(color);
            vertex.m_texturePosition = (*shape)[i];
            SetWave(config->m_wave, vertex);
            vertex.m_unk28.m_w = angle;
            if (hasPoints)
            {
                const ShapeDetail::Point& point = detail->m_points[i];
                vertex.m_position.m_z += point.m_depth;
                m_unk188 = Min(m_unk188, vertex.m_position.m_z);
                m_unk18C = Max(m_unk18C, vertex.m_position.m_z);
                vertex.m_unk28.m_x *= point.m_waveFactor;
                vertex.m_unk28.m_y *= point.m_waveFactor;
            }
        }
    }
    else
    {
        indices = &m_geometry.m_stillIndices[u32(texture)].m_indices;
        Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
        vertices.resize(count);
        for (u32 i = 0; i < count; ++i)
        {
            SerializedVertex& vertex = vertices[i];
            const Vec2& position = positions[i];
            vertex.m_position.m_x = position.m_x;
            vertex.m_position.m_y = position.m_y;
            vertex.m_position.m_z = GetShapeDepth(config, depths, position, bounds.GetMin(), scale);
            vertex.m_color = ColorInteger(color);
            vertex.m_texturePosition = (*shape)[i];
            if (hasPoints)
            {
                const ShapeDetail::Point& point = detail->m_points[i];
                vertex.m_position.m_z += point.m_depth;
                m_unk188 = Min(m_unk188, vertex.m_position.m_z);
                m_unk18C = Max(m_unk18C, vertex.m_position.m_z);
            }
        }
    }

    u32 triangleCount = detail->m_triangles.size();
    indices->Reserve(triangleCount * 3);
    for (u32 i = 0; i < triangleCount; ++i)
    {
        const ShapeDetail::Triangle& triangle = detail->m_triangles[i];
        indices->push_back(triangle.m_a);
        indices->push_back(triangle.m_b);
        indices->push_back(triangle.m_c);
    }
}

void Frise::AddPolygon(const TextureShape* shape, const ShapeDetail* detail, s32 texture)
{
    m_builder->m_unk34_6 = 1;
    u32 count = shape->size();
    m_unk134 = Min(count - 1, m_unk134);
    FloatPair sum = (*shape)[0].Load();
    for (u32 i = 1; i < count; ++i)
        sum = Add(sum, (*shape)[i].Load());
    sum = Multiply(sum, 1.0f / count);
    Vec2 center = sum;

    Aabb bounds;
    Vector<Vec2> positions;
    for (u32 i = 0; i < count; ++i)
    {
        const Vec2& point = (*shape)[(i + m_unk134) % count];
        Vec2 position((point.m_x - center.m_x) * m_builder->m_unk1C.m_y, (center.m_y - point.m_y) * m_builder->m_unk1C.m_x);
        positions.push_back(position);
        if (i == 0)
            bounds.SetPoint(position);
        else
            bounds.Add(position);
    }
    u16* triangles = static_cast<u16*>(operator new(u32(count * 4) * sizeof(u16), MemoryId_Frise));
    u32 indexCount = Triangulate(&positions[0], count, triangles) * 3;
    if (indexCount > 2)
    {
        FriseConfig* config = GetConfig();
        u32 color = config->m_textures[texture].m_color;
        bbool hasPoints = detail && detail->m_points.size();
        Vec2 depths(config->m_unkE8 - config->m_unkE4, config->m_unkDC - config->m_unkE0);
        Vec2 scale(Vec2::c_zero);
        f32 width = bounds.GetWidth();
        if (width > 0.00001f)
            scale.m_x = 1.0f / width;
        f32 height = bounds.GetHeight();
        if (height > 0.00001f)
            scale.m_y = 1.0f / height;
        Vector<u16>* indices;
        if (m_builder->m_unk34_5)
        {
            indices = &m_geometry.m_movingIndices[u32(texture)].m_indices;
            f32 angle = GetWaveAngle(config);
            Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
            vertices.resize(count);
            for (u32 i = 0; i < count; ++i)
            {
                SerializedVertexDetail& vertex = vertices[i];
                const Vec2& position = positions[i];
                u32 index = (i + m_unk134) % count;
                vertex.m_position.m_x = position.m_x;
                vertex.m_position.m_y = position.m_y;
                vertex.m_position.m_z = GetShapeDepth(config, depths, position, bounds.GetMin(), scale);
                vertex.m_color = ColorInteger(color);
                vertex.m_texturePosition = (*shape)[index];
                SetWave(config->m_wave, vertex);
                vertex.m_unk28.m_w = angle;
                if (hasPoints)
                {
                    const ShapeDetail::Point& point = detail->m_points[index];
                    vertex.m_position.m_z += point.m_depth;
                    m_unk188 = Min(m_unk188, vertex.m_position.m_z);
                    m_unk18C = Max(m_unk18C, vertex.m_position.m_z);
                    vertex.m_unk28.m_x *= point.m_waveFactor;
                    vertex.m_unk28.m_y *= point.m_waveFactor;
                }
            }
        }
        else
        {
            indices = &(m_geometry.m_stillIndices.begin() + texture)->m_indices;
            Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
            vertices.resize(count);
            for (u32 i = 0; i < count; ++i)
            {
                SerializedVertex& vertex = vertices[i];
                const Vec2& position = positions[i];
                u32 index = (m_unk134 + i) % count;
                vertex.m_position.m_x = position.m_x;
                vertex.m_position.m_y = position.m_y;
                vertex.m_position.m_z = GetShapeDepth(config, depths, position, bounds.GetMin(), scale);
                vertex.m_color = ColorInteger(color);
                vertex.m_texturePosition = (*shape)[index];
                if (hasPoints)
                {
                    const ShapeDetail::Point& point = detail->m_points[index];
                    vertex.m_position.m_z += point.m_depth;
                    m_unk188 = Min(m_unk188, vertex.m_position.m_z);
                    m_unk18C = Max(m_unk18C, vertex.m_position.m_z);
                }
            }
        }
        indices->Reserve(indexCount);
        for (u32 i = 0; i < indexCount; ++i)
            indices->push_back(triangles[i]);
    }
    ::operator delete(triangles);
}

void Frise::MakeStrip(const FriseConfig* config, const TextureShape* shape, FriseEdges& edges, FriseEdgeRuns& runs)
{
    Vec2 high = (*shape)[0];
    Vec2 low(high.m_x, (*shape)[1].m_y);
    m_builder->m_unk8 = AbsSingle((*shape)[1].m_x - high.m_x);
    f32 length = FitHeight(config, edges, high, low);
    MakeEdges(edges);
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    StretchEdges(edges, length);
    if (!Unk28853C(edges, runs))
        return;
    FriseEdgeRun& run = runs[0];
    Unk29ADDC(config, edges, run);
    FitRun(edges, run);
    AddStrip(edges, run, high, low);
}

// The bends make the edges shorter. Makes both ends longer, so that they are as
// long as the line again
void Frise::StretchEdges(FriseEdges& edges, f32 length)
{
    if (0.0f == length || !GetEdgeCount())
        return;
    f32 sum = 0.0f;
    for (u32 i = 0; i < GetEdgeCount(); ++i)
        sum += edges[i].m_length;
    f32 rest = 0.5f * (length - sum);
    if (rest > 0.00001f)
    {
        FriseEdge& first = edges[0];
        FloatPair move = (first.m_direction * rest).Load();
        first.m_isCut = 0;
        first.m_vector += move;
        first.m_length += rest;
        first.m_position -= move;
        first.m_startLow -= move;
        first.m_startHigh -= move;
        first.m_low = first.m_startLow;
        first.m_high = first.m_startHigh;

        FriseEdge& last = edges[m_builder->m_edgeCount - 1];
        move = (last.m_direction * rest).Load();
        last.m_isCut = 0;
        last.m_vector += move;
        last.m_length += rest;
        last.m_endLow += move;
        last.m_endHigh += move;
    }
}

// Makes the strip as high as it has to be for the length of the line. Returns
// the length, or 0
f32 Frise::FitHeight(const FriseConfig* config, const FriseEdges& edges, const Vec2& high, const Vec2& low)
{
    u32 count = m_points.GetSize();
    f32 length = 0.0f;
    if (!config->m_unk110)
        return length;
    if (!(m_builder->m_unk8 > 0.0f))
        return length;
    if (count <= 1)
        return length;
    f32 size = AbsSingle(high.m_y - low.m_y);
    f32 scale = size * m_builder->m_unk1C.m_x / (m_builder->m_unk1C.m_y * m_builder->m_unk8);
    for (u32 i = 0; i < count - 1; ++i)
        length += m_points.GetPoints()[i].m_length;
    m_builder->m_unk1C.m_x = length * scale;
    return length;
}

void Frise::FindShape(const FriseConfig::Texture& texture, const TextureShape*& shape, const ShapeDetail*& detail)
{
    if (texture.GetPath().IsDefault())
        return;
    Texture* resource = texture.m_material.GetTexture(0).Get();
    TextureAtlas* atlas = NULL;
    if (resource)
    {
        if (resource->NeedsUnk2D877C())
            resource->Unk2D877C();
        atlas = resource->GetAtlas();
    }
    if (!atlas)
        return;
    u32 count = atlas->GetCount();
    if (!count)
        return;
    m_unk130 = Min(count - 1, m_unk130);
    shape = atlas->GetShape(m_unk130);
    detail = atlas->GetDetail(m_unk130);
}

// The picture is used once from the start to the end
void Frise::FitRun(const FriseEdges& edges, FriseEdgeRun& run)
{
    f32 sum = 0.0f;
    for (u32 i = 0; i < GetEdgeCount(); ++i)
        sum += edges[i].m_unk44;
    if (sum > 0.0f)
        run.m_unk10 = m_builder->m_unk8 / sum;
}

void Frise::AddStrip(const FriseEdges& edges, const FriseEdgeRun& run, Vec2& high, Vec2& low)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    if (m_builder->m_unk34_1)
    {
        f32 y = high.m_y;
        high.m_y = low.m_y;
        low.m_y = y;
    }
    if (m_builder->m_unkC < 0.0f)
        low.m_x = high.m_x += m_builder->m_unk8;
    u16 firstHigh = 0, firstLow = 0;
    u32 startLow, startHigh, endHigh, endLow;
    if (m_builder->m_edgeCount > 1)
        Unk28FB64(config->m_textures[run.m_texture], startHigh, startLow, endHigh, endLow, 0);
    else
    {
        GetColors(config->m_textures[run.m_texture], startHigh, startLow);
        endHigh = startHigh;
        endLow = startLow;
    }
    if (m_builder->m_unk34_5)
        Unk292E14(config, edges, run, m_geometry.m_movingIndices[run.m_texture].m_indices, startHigh, startLow, endHigh, endLow, firstHigh, firstLow, high, low, m_builder->m_unkC);
    else
        Unk296C28(config, edges, run, m_geometry.m_stillIndices[run.m_texture].m_indices, startHigh, startLow, endHigh, endLow, firstHigh, firstLow, high, low, m_builder->m_unkC);
}

f32 Frise::GetWaveAngle(const FriseConfig* config) const
{
    f32 angle = 0.0f;
    if (config->m_wave.m_hasAngle)
        angle = config->m_wave.m_angle;
    else if (m_points.GetSize() > 1)
    {
        const Vec2& direction = m_points.GetPoints()[0].m_direction;
        if (IsUnit(direction))
            angle = atan2f(direction.m_y, direction.m_x);
    }
    return angle;
}

}  // namespace engine

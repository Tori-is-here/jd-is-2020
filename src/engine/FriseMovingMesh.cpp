#include "Frise.h"
#include "Random.h"

namespace engine {

// The mesh whose vertices each have their own wave

// The last vertex from index on that moves, or -1
s32 Frise::FindMovingVertex(u32 index) const
{
    for (s32 i = index; i >= 0; --i)
    {
        const SerializedVertexDetail& vertex = m_geometry.m_movingVertices[i];
        if (0.0f != vertex.m_unk28.m_x || 0.0f != vertex.m_unk28.m_y)
            return i;
    }
    return -1;
}

// Each vertex starts a bit later in the wave than the last one
void Frise::SetWave(const FriseConfig::Wave& wave, SerializedVertexDetail& vertex)
{
    vertex.m_unk18.m_x = wave.m_unk8;
    vertex.m_unk18.m_y = wave.m_unkC;
    vertex.m_unk18.m_z = m_builder->m_unk14;
    vertex.m_unk18.m_w = m_builder->m_unk18;
    vertex.m_unk28.m_x = wave.m_unk18;
    vertex.m_unk28.m_y = wave.m_unk1C;
    vertex.m_unk28.m_z = m_builder->m_unk10;
    vertex.m_unk38 = Vec2::c_zero;
    m_builder->m_unk10 += wave.m_unk20;
    m_builder->m_unk14 += wave.m_unk10;
    m_builder->m_unk18 += wave.m_unk14;
}

void Frise::CopyWave(SerializedVertexDetail& vertex, SerializedVertexDetail& from)
{
    vertex.m_unk18 = from.m_unk18;
    vertex.m_unk28 = from.m_unk28;
    vertex.m_unk38 = from.m_unk38;
}

void Frise::Unk290CC0()
{
    if (!m_movingMesh)
        return;
    m_movingMesh->m_mesh.DestroyBuffers(3);
    delete m_movingMesh;
    m_movingMesh = NULL;
}

void Frise::Unk290D30()
{
    Vector<FriseIndices>& lists = m_geometry.m_movingIndices;
    u32 vertexCount = m_geometry.m_movingVertices.size();
    u32 count = lists.size();
    FriseConfig* config = GetConfig();
    Mesh& mesh = m_movingMesh->m_mesh;
    Mesh::VertexFormat vertices;
    vertices.m_count = vertexCount;
    vertices.m_format = 0x8187;
    vertices.m_size = sizeof(SerializedVertexDetail);
    vertices.m_bufferCount = 0;
    vertices.m_unk10 = 2;
    u32 indexCount = 0;
    for (u32 i = 0; i < count; ++i)
        indexCount += m_geometry.m_movingIndices[i].m_indices.size();
    Mesh::IndexFormat indices;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    indices.m_count = indexCount;
    MeshKey key;
    mesh.CreateBuffers(key, vertices, indices);
    void* data = NULL;
    mesh.LockVertices(data);
    CopyMemory(data, &m_geometry.m_movingVertices[0], vertexCount * sizeof(SerializedVertexDetail));
    mesh.UnlockVertices();
    u16* to = NULL;
    mesh.LockIndices(to);
    u32 first = 0;
    for (u32 i = 0; i < count; ++i)
    {
        FriseIndices& list = m_geometry.m_movingIndices[i];
        u32 size = list.m_indices.size();
        AddPart(mesh, config->m_textures[list.m_material]);
        u16 index = mesh.GetPartCount() - 1;
        mesh.GetPartMaterial(index).SetUnkAC(1);
        MeshPart& part = mesh.GetPart(index);
        part.m_first = first;
        part.m_count = size;
        CopyMemory(to, &list.m_indices[0], size * sizeof(u16));
        to += size;
        first += u16(size);
    }
    mesh.UnlockIndices();
}

// Makes the mesh from the vertices, and finds its size
void Frise::Unk290F98()
{
    u32 count = m_geometry.m_movingVertices.size();
    if (count < 3)
    {
        m_geometry.m_movingVertices.clear();
        m_geometry.m_movingIndices.clear();
        return;
    }
    RemoveEmpty(m_geometry.m_movingIndices);
    if (m_geometry.m_movingIndices.size() == 0)
    {
        m_geometry.m_movingVertices.clear();
        return;
    }
    m_movingMesh = new (MemoryId_Frise) FriseMovingMesh;
    Unk290D30();
    m_movingMesh->m_localBounds.SetPoint(*reinterpret_cast<Vec2*>(&m_geometry.m_movingVertices[0].m_position));
    for (u32 i = 1; i < count; ++i)
        m_movingMesh->m_localBounds.Add(*reinterpret_cast<Vec2*>(&m_geometry.m_movingVertices[i].m_position));
    AddWaveSize(m_movingMesh->m_localBounds);
}

// Puts a vertex where it is without a wave
static inline void StopWave(SerializedVertexDetail& vertex)
{
    vertex.m_unk18.m_x = 0.0f;
    vertex.m_unk18.m_y = 0.0f;
    vertex.m_unk18.m_z = 0.0f;
    vertex.m_unk18.m_w = 0.0f;
    vertex.m_unk28.m_x = 0.0f;
    vertex.m_unk28.m_y = 0.0f;
    vertex.m_unk28.m_z = 0.0f;
    vertex.m_unk28.m_w = 0.0f;
    vertex.m_unk38 = Vec2::c_zero;
}

static inline f32 GetDistance(const Vec2& a, const Vec2& b) { return Sqrt(GetSquaredLength(a - b)); }

// Each bend is a fan of triangles around its inner corner. This one is a
// smooth curve, for edges with different sizes
void Frise::AddMovingCurve(Vector<u16>& indices, FriseBend& bend)
{
    f32 angle = AbsSingle(bend.m_next->m_angle);
    u32 first = *bend.m_outer;
    u32 count = GetCornerCount(angle, bend.m_config->m_cornerSmoothness, GetBendScale(*bend.m_next, *bend.m_edge));
    f32 step = 1.0f / f32(count);
    Vec2 start = bend.m_from;
    Vec2 end = bend.m_to;
    Vec2 startDirection = start;
    Vec2 endDirection = end;
    GetBendDirections(*bend.m_edge, *bend.m_next, startDirection, endDirection, 1.0f, 1.0f);
    Vec2 last = start;
    Vec2 texturePosition = *bend.m_texture;
    f32 total = 0.0f;
    f32 textureScale = *bend.m_direction * GetTextureLength(bend.m_run->m_unk10, angle);
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    u32 size = vertices.size();
    vertices.resize(size + Max(u32(1), count));
    *bend.m_outer = size;
    u16 before = *bend.m_outer - 1;
    for (u32 i = 1; i < count; ++i)
    {
        f32 to = f32(i) * step;
        Vec2 position = start * (1.0f - to) * (1.0f - to) * (1.0f - to) + startDirection * 3.0f * to * (1.0f - to) * (1.0f - to) + endDirection * 3.0f * to * to * (1.0f - to) + end * to * to * to;
        f32 length = textureScale * GetDistance(position, last);
        total += length;
        texturePosition.m_x += length;
        SerializedVertexDetail& vertex = vertices[*bend.m_outer];
        GetPosition(position, vertex.m_position, bend.m_depth);
        vertex.m_texturePosition = texturePosition;
        vertex.m_color = ColorInteger(bend.m_color);
        CopyWave(vertex, vertices[first]);
        indices.push_back(*bend.m_outer);
        indices.push_back(*bend.m_corner);
        indices.push_back(*bend.m_outer);
        ++*bend.m_outer;
        last = position;
    }
    total += textureScale * GetDistance(end, last);
    f32 half = 0.5f * total;
    CenterBend(bend, vertices[first].m_texturePosition, half, half);
    if (bend.m_next->m_isCut && *bend.m_index == bend.m_run->m_count - 1)
        half *= 2.0f;
    if (!bend.m_edge->m_isCut)
    {
        for (u32 i = 1; i < count; ++i)
            vertices[s32(before + i)].m_texturePosition.m_x -= half;
    }
    bend.m_texture->m_x += total;
}

// A part of a circle
void Frise::AddMovingArc(Vector<u16>& indices, FriseBend& bend)
{
    u32 first = *bend.m_outer;
    u32 count;
    f32 angle, step, half;
    GetBendSteps(bend.m_config, *bend.m_next, count, angle, step, half, bend.m_run->m_unk10, *bend.m_direction);
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    u32 size = vertices.size();
    vertices.resize(size + Max(u32(1), count));
    CenterBend(bend, vertices[*bend.m_outer].m_texturePosition, half, half);
    *bend.m_outer = size;
    f32 cos, sin;
    SinCos(cos, sin, -angle * Select(bend.m_next->m_angle, 1.0f, -1.0f));
    for (u32 i = 1; i < count; ++i)
    {
        bend.m_texture->m_x += step;
        bend.m_from = RotateAround(bend.m_from, bend.m_center, cos, sin);
        SerializedVertexDetail& vertex = vertices[*bend.m_outer];
        GetPosition(bend.m_from, vertex.m_position, bend.m_depth);
        vertex.m_texturePosition = *bend.m_texture;
        vertex.m_color = ColorInteger(bend.m_color);
        CopyWave(vertex, vertices[first]);
        indices.push_back(*bend.m_outer);
        indices.push_back(*bend.m_corner);
        indices.push_back(*bend.m_outer);
        ++*bend.m_outer;
    }
    bend.m_texture->m_x += step;
}

// Only one more vertex
void Frise::AddMovingTip(Vector<u16>& indices, FriseBend& bend)
{
    u32 first = *bend.m_outer;
    f32 before = GetTextureLength(SubtractPairs(bend.m_from, bend.m_tip), bend.m_next->m_angle, bend.m_run->m_unk10, *bend.m_direction);
    f32 after = before;
    if (!HasSameSize(*bend.m_edge, *bend.m_next))
        after = GetTextureLength(SubtractPairs(bend.m_to, bend.m_tip), bend.m_next->m_angle, bend.m_run->m_unk10, *bend.m_direction);
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    CenterBend(bend, vertices[*bend.m_outer].m_texturePosition, before, after);
    *bend.m_outer = size;
    bend.m_texture->m_x += before;
    SerializedVertexDetail& vertex = vertices[*bend.m_outer];
    GetPosition(bend.m_tip, vertex.m_position, bend.m_depth);
    vertex.m_texturePosition = *bend.m_texture;
    vertex.m_color = ColorInteger(bend.m_color);
    CopyWave(vertex, vertices[first]);
    indices.push_back(*bend.m_outer);
    indices.push_back(*bend.m_corner);
    indices.push_back(*bend.m_outer);
    ++*bend.m_outer;
    bend.m_texture->m_x += after;
}

void Frise::AddMovingBend(Vector<u16>& indices, FriseBend& bend)
{
    if (bend.m_next->m_angle == 0.0f)
        return;
    u32 first;
    if (bend.m_next->m_angle > 0.0f)
    {
        bend.m_corner = bend.m_low;
        bend.m_outer = bend.m_high;
        bend.m_depth = m_builder->m_unk24;
        bend.m_from = bend.m_edge->m_endHigh;
        bend.m_center = bend.m_next->m_low;
        bend.m_to = bend.m_next->m_startHigh;
        bend.m_tip = bend.m_next->m_high;
        bend.m_texture = bend.m_highTexture;
        bend.m_rest = bend.m_highRest;
        bend.m_color = m_geometry.m_movingVertices[*bend.m_outer].m_color.GetValue();
        first = *bend.m_outer;
    }
    else
    {
        bend.m_corner = bend.m_high;
        bend.m_outer = bend.m_low;
        bend.m_depth = m_builder->m_unk28;
        bend.m_from = bend.m_edge->m_endLow;
        bend.m_center = bend.m_next->m_high;
        bend.m_to = bend.m_next->m_startLow;
        bend.m_tip = bend.m_next->m_low;
        bend.m_texture = bend.m_lowTexture;
        bend.m_rest = bend.m_lowRest;
        bend.m_color = m_geometry.m_movingVertices[*bend.m_outer].m_color.GetValue();
        first = *bend.m_outer;
    }
    indices.push_back(*bend.m_corner);
    indices.push_back(*bend.m_outer);
    if (bend.m_config->m_areBendsSmooth)
    {
        if (HasSameSize(*bend.m_edge, *bend.m_next))
            AddMovingArc(indices, bend);
        else
            AddMovingCurve(indices, bend);
    }
    else
        AddMovingTip(indices, bend);
    SerializedVertexDetail& vertex = m_geometry.m_movingVertices[*bend.m_outer];
    GetPosition(bend.m_to, vertex.m_position, bend.m_depth);
    vertex.m_texturePosition = *bend.m_texture;
    vertex.m_color = ColorInteger(bend.m_color);
    CopyWave(vertex, m_geometry.m_movingVertices[first]);
    indices.push_back(*bend.m_outer);
}

// All edges of the run but the last one, each with the bend after it
void Frise::AddMovingBends(FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 high, u32 low, u16& firstHigh, u16& firstLow, Vec2& highPosition, Vec2& lowPosition, f32& highRest, f32& lowRest, f32 direction)
{
    u32 i = 1;
    FriseBend bend;
    bend.m_edge = &edges[run.m_first];
    bend.m_run = &run;
    bend.m_config = config;
    bend.m_low = &firstLow;
    bend.m_high = &firstHigh;
    bend.m_direction = &direction;
    bend.m_lowTexture = &lowPosition;
    bend.m_highTexture = &highPosition;
    bend.m_lowRest = &lowRest;
    bend.m_highRest = &highRest;
    bend.m_index = &i;
    for (; i < run.m_count; ++i)
    {
        bend.m_next = &edges[(run.m_first + i) % m_builder->m_edgeCount];
        if (Unk27BF78(*bend.m_edge))
        {
            m_builder->m_unk34_0 = 0;
            MoveTexture(run, *bend.m_edge, highPosition, lowPosition, direction, highRest, lowRest);
            bend.m_edge = bend.m_next;
            continue;
        }
        if (!bend.m_edge->m_isCut)
        {
            if (!m_builder->m_unk34_0)
                AddMovingStart(config->m_wave, *bend.m_edge, high, low, firstHigh, firstLow, highPosition, lowPosition);
            MoveTexture(run, *bend.m_edge, highPosition, lowPosition, direction, highRest, lowRest);
            Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
            u32 size = vertices.size();
            vertices.resize(size + 2);
            SerializedVertexDetail& vertex0 = vertices[size];
            SerializedVertexDetail& vertex1 = vertices[size + 1];
            GetEndLow(*bend.m_edge, vertex0.m_position);
            vertex0.m_texturePosition = lowPosition;
            vertex0.m_color = ColorInteger(low);
            StopWave(vertex0);
            GetEndHigh(*bend.m_edge, vertex1.m_position);
            vertex1.m_texturePosition = highPosition;
            vertex1.m_color = ColorInteger(high);
            SetWave(config->m_wave, vertex1);
            SetWaveAngle(config->m_wave, Vec2(bend.m_next->m_bend.m_y, -bend.m_next->m_bend.m_x), vertex1);
            AddMovingTriangles(indices, firstLow, firstHigh, bend.m_next->m_angle < 0.0f);
            highRest = 0.0f;
            lowRest = 0.0f;
        }
        if (Unk27BF78(*bend.m_next))
        {
            m_builder->m_unk34_0 = 0;
            bend.m_edge = bend.m_next;
            continue;
        }
        if (!m_builder->m_unk34_0)
            AddMovingEnd(config->m_wave, *bend.m_edge, high, low, firstHigh, firstLow, highPosition, lowPosition);
        AddMovingBend(indices, bend);
        bend.m_edge = bend.m_next;
    }
    if (Unk27BF78(*bend.m_edge))
        MoveTexture(run, *bend.m_edge, highPosition, lowPosition, direction, highRest, lowRest);
}

// The first two vertices of a strip
void Frise::AddMovingStart(const FriseConfig::Wave& wave, const FriseEdge& edge, u32 high, u32 low, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition)
{
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    m_builder->m_unk34_0 = 1;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    firstLow = size;
    firstHigh = firstLow + 1;
    SerializedVertexDetail& vertex0 = vertices[firstLow];
    SerializedVertexDetail& vertex1 = vertices[firstHigh];
    GetStartLow(edge, vertex0.m_position);
    vertex0.m_texturePosition = lowPosition;
    vertex0.m_color = ColorInteger(low);
    StopWave(vertex0);
    GetStartHigh(edge, vertex1.m_position);
    vertex1.m_texturePosition = highPosition;
    vertex1.m_color = ColorInteger(high);
    SetWave(wave, vertex1);
    SetWaveAngle(wave, edge.m_direction, vertex1);
}

// The same where the edge ends
void Frise::AddMovingEnd(const FriseConfig::Wave& wave, const FriseEdge& edge, u32 high, u32 low, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition)
{
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    m_builder->m_unk34_0 = 1;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    firstLow = size;
    firstHigh = firstLow + 1;
    SerializedVertexDetail& vertex0 = vertices[firstLow];
    SerializedVertexDetail& vertex1 = vertices[firstHigh];
    GetEndLow(edge, vertex0.m_position);
    vertex0.m_texturePosition = lowPosition;
    vertex0.m_color = ColorInteger(low);
    StopWave(vertex0);
    GetEndHigh(edge, vertex1.m_position);
    vertex1.m_texturePosition = highPosition;
    vertex1.m_color = ColorInteger(high);
    SetWave(wave, vertex1);
    SetWaveAngle(wave, edge.m_direction, vertex1);
}

// The strip of a run, with its picture going along the line
void Frise::Unk292E14(FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 startHigh, u32 startLow, u32 endHigh, u32 endLow, u16& firstHigh, u16& firstLow, Vec2& highPosition, Vec2& lowPosition, f32 direction)
{
    f32 highRest = 0.0f;
    f32 lowRest = 0.0f;
    m_builder->m_unk34_0 = 0;
    const FriseEdge& edge = edges[run.m_first];
    if (!Unk27BF78(edge) && !edge.m_isCut)
    {
        bbool isAfterHole = 0;
        if ((run.m_first || m_points.IsLoop())
            && Unk27BF78(edges[(run.m_first - 1 + m_builder->m_edgeCount) % m_builder->m_edgeCount]))
        {
            isAfterHole = 1;
            m_builder->m_unk34_0 = 1;
            Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
            u32 size = vertices.size();
            vertices.resize(size + 2);
            firstLow = size;
            firstHigh = firstLow + 1;
            Vec2 position = edge.m_startLow - edge.m_direction * config->m_origin * m_builder->m_unk1C.m_x;
            SerializedVertexDetail& vertex0 = vertices[firstLow];
            SerializedVertexDetail& vertex1 = vertices[firstHigh];
            GetLow(position, vertex0.m_position);
            vertex0.m_texturePosition = lowPosition;
            vertex0.m_color = ColorInteger(startLow);
            StopWave(vertex0);
            position += GetStartSide(edge);
            GetHigh(position, vertex1.m_position);
            vertex1.m_texturePosition = highPosition;
            vertex1.m_color = ColorInteger(startHigh);
            SetWave(config->m_wave, vertex1);
            SetWaveAngle(config->m_wave, edge.m_direction, vertex1);
        }
        if (!isAfterHole)
            AddMovingStart(config->m_wave, edge, endHigh, endLow, firstHigh, firstLow, highPosition, lowPosition);
    }
    AddMovingBends(config, edges, run, indices, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, highRest, lowRest, direction);
    u32 index = (m_builder->m_edgeCount + run.m_first + run.m_count - 1) % m_builder->m_edgeCount;
    const FriseEdge& last = edges[index];
    if (!last.m_isCut && !Unk27BF78(last))
    {
        if (!m_builder->m_unk34_0)
            AddMovingStart(config->m_wave, last, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition);
        Vec2 offset(0.0f, 0.0f);
        if ((index < m_builder->m_edgeCount - 1 || m_points.IsLoop()) && Unk27BF78(edges[(index + 1) % m_builder->m_edgeCount]))
            offset = last.m_direction * config->m_origin * m_builder->m_unk1C.m_x;
        Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
        u32 size = vertices.size();
        vertices.resize(size + 2);
        SerializedVertexDetail& vertex0 = vertices[size];
        SerializedVertexDetail& vertex1 = vertices[size + 1];
        f32 length = direction * (last.m_unk44 * run.m_unk10);
        highPosition.m_x += length + highRest;
        lowPosition.m_x += length + lowRest;
        Vec2 position = last.m_endLow + offset;
        GetLow(position, vertex0.m_position);
        vertex0.m_texturePosition = lowPosition;
        vertex0.m_color = ColorInteger(endLow);
        StopWave(vertex0);
        position = position + GetEndSide(last);
        GetHigh(position, vertex1.m_position);
        vertex1.m_texturePosition = highPosition;
        vertex1.m_color = ColorInteger(endHigh);
        SetWave(config->m_wave, vertex1);
        SetWaveAngle(config->m_wave, last.m_direction, vertex1);
        AddMovingTriangles(indices, firstLow, firstHigh, IsNegative(highRest - lowRest));
    }
}

// Connects the last two vertices with the two before them, and goes on from
// there. The direction of the diagonal depends on the colors
void Frise::AddMovingTriangles(Vector<u16>& indices, u16& low, u16& high, bbool isLeft)
{
    u16 count = m_geometry.m_movingVertices.size();
    indices.push_back(low);
    indices.push_back(high);
    CompareColors(isLeft, m_geometry.m_movingVertices[low].m_color.GetValue(), m_geometry.m_movingVertices[count - 2].m_color.GetValue());
    if (isLeft)
    {
        low = count - 2;
        indices.push_back(low);
        indices.push_back(high);
        high = count - 1;
        indices.push_back(high);
        indices.push_back(low);
    }
    else
    {
        high = count - 1;
        indices.push_back(high);
        indices.push_back(low);
        indices.push_back(high);
        low = count - 2;
        indices.push_back(low);
    }
}

// Two triangles on their own. The depths are added to those of the sides
void Frise::AddMovingQuad(const FriseConfig::Wave& wave, Vector<u16>& indices, const Vec2* positions, const Vec2* texturePositions, const u32* colors, bbool isFirst, bbool isStartMoving, bbool isEndMoving, const f32* depths)
{
    Vector<SerializedVertexDetail>& vertices = m_geometry.m_movingVertices;
    u32 size = vertices.size();
    vertices.resize(size + 4);
    Vec2 direction = SubtractPairs(positions[2], positions[0]);
    direction.Normalize();
    u16 low = size;
    u16 high = low + 1;
    SerializedVertexDetail& vertex0 = vertices[low];
    GetLow(positions[0], vertex0.m_position);
    vertex0.m_color = ColorInteger(colors[0]);
    vertex0.m_texturePosition = texturePositions[0];
    StopWave(vertex0);
    SerializedVertexDetail& vertex1 = vertices[high];
    GetHigh(positions[1], vertex1.m_position);
    vertex1.m_color = ColorInteger(colors[1]);
    vertex1.m_texturePosition = texturePositions[1];
    if (isStartMoving)
    {
        SetWave(wave, vertex1);
        SetWaveAngle(wave, direction, vertex1);
    }
    else
        StopWave(vertex1);
    SerializedVertexDetail& vertex2 = vertices[low + 2];
    GetLow(positions[2], vertex2.m_position);
    vertex2.m_color = ColorInteger(colors[2]);
    vertex2.m_texturePosition = texturePositions[2];
    StopWave(vertex2);
    SerializedVertexDetail& vertex3 = vertices[high + 2];
    GetHigh(positions[3], vertex3.m_position);
    vertex3.m_color = ColorInteger(colors[3]);
    vertex3.m_texturePosition = texturePositions[3];
    if (isEndMoving)
    {
        SetWave(wave, vertex3);
        SetWaveAngle(wave, direction, vertex3);
    }
    else
        StopWave(vertex3);
    if (depths)
    {
        vertex0.m_position.m_z += depths[0];
        vertex1.m_position.m_z += depths[1];
        vertex2.m_position.m_z += depths[2];
        vertex3.m_position.m_z += depths[3];
    }
    AddMovingTriangles(indices, low, high, isFirst);
}

// So that friezes that look the same don't move together
void Frise::Unk293E74()
{
    m_unk12C = RandomGenerator::Get().GetFloat(0.0f, 6.2831855f);
}

}  // namespace engine

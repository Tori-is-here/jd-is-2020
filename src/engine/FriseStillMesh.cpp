#include "Frise.h"

namespace engine {

// The mesh whose vertices stay where they are

void Frise::Unk294A5C()
{
    if (!m_stillMesh)
        return;
    m_stillMesh->m_mesh.DestroyBuffers(3);
    delete m_stillMesh;
    m_stillMesh = NULL;
}

void Frise::Unk294ACC()
{
    Vector<FriseIndices>& lists = m_geometry.m_stillIndices;
    u32 vertexCount = m_geometry.m_stillVertices.size();
    u32 count = lists.size();
    FriseConfig* config = GetConfig();
    Mesh& mesh = m_stillMesh->m_mesh;
    Mesh::VertexFormat vertices;
    vertices.m_count = vertexCount;
    vertices.m_format = 7;
    vertices.m_size = sizeof(SerializedVertex);
    vertices.m_bufferCount = 0;
    vertices.m_unk10 = 3;
    u32 indexCount = 0;
    for (u32 i = 0; i < count; ++i)
        indexCount += m_geometry.m_stillIndices[i].m_indices.size();
    Mesh::IndexFormat indices;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    indices.m_count = indexCount;
    MeshKey key;
    mesh.CreateBuffers(key, vertices, indices);
    void* data = NULL;
    mesh.LockVertices(data);
    CopyMemory(data, &m_geometry.m_stillVertices[0], vertexCount * sizeof(SerializedVertex));
    mesh.UnlockVertices();
    u16* to;
    mesh.LockIndices(to);
    u32 first = 0;
    for (u32 i = 0; i < count; ++i)
    {
        FriseIndices& list = m_geometry.m_stillIndices[i];
        u32 size = list.m_indices.size();
        AddPart(mesh, config->m_textures[list.m_material]);
        MeshPart& part = mesh.GetPart(mesh.GetPartCount() - 1);
        part.m_first = first;
        part.m_count = size;
        CopyMemory(to, &list.m_indices[0], size * sizeof(u16));
        to += size;
        first += u16(size);
    }
    mesh.UnlockIndices();
}

// Makes the mesh from the vertices, and finds its size
void Frise::Unk294D10()
{
    u32 count = m_geometry.m_stillVertices.size();
    if (count < 3)
    {
        m_geometry.m_stillVertices.clear();
        m_geometry.m_stillIndices.clear();
        return;
    }
    RemoveEmpty(m_geometry.m_stillIndices);
    if (m_geometry.m_stillIndices.size() == 0)
    {
        m_geometry.m_stillVertices.clear();
        return;
    }
    m_stillMesh = new (MemoryId_Frise) FriseStillMesh;
    Unk294ACC();
    m_stillMesh->m_localBounds.SetPoint(*reinterpret_cast<Vec2*>(&m_geometry.m_stillVertices[0].m_position));
    for (u32 i = 1; i < count; ++i)
        m_stillMesh->m_localBounds.Add(*reinterpret_cast<Vec2*>(&m_geometry.m_stillVertices[i].m_position));
}

static inline f32 GetDistance(const Vec2& a, const Vec2& b) { return Sqrt(GetSquaredLength(a - b)); }

// The bends are like those of the moving mesh
void Frise::AddStillCurve(Vector<u16>& indices, FriseBend& bend)
{
    f32 angle = AbsSingle(bend.m_next->m_angle);
    u32 first = *bend.m_outer;
    u32 count = GetCornerCount(angle, bend.m_config->m_cornerSmoothness, GetBendScale(*bend.m_next, *bend.m_edge));
    f32 step = 1.0f / f32(count);
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + Max(u32(1), count));
    Vec2 start = bend.m_from;
    Vec2 end = bend.m_to;
    Vec2 startDirection = start;
    Vec2 endDirection = end;
    GetBendDirections(*bend.m_edge, *bend.m_next, startDirection, endDirection, 1.0f, 1.0f);
    Vec2 last = start;
    Vec2 texturePosition = *bend.m_texture;
    f32 total = 0.0f;
    f32 textureScale = *bend.m_direction * GetTextureLength(bend.m_run->m_unk10, angle);
    *bend.m_outer = size;
    u16 before = *bend.m_outer - 1;
    for (u32 i = 1; i < count; ++i)
    {
        f32 to = f32(i) * step;
        Vec2 position = start * (1.0f - to) * (1.0f - to) * (1.0f - to) + startDirection * 3.0f * to * (1.0f - to) * (1.0f - to) + endDirection * 3.0f * to * to * (1.0f - to) + end * to * to * to;
        f32 length = textureScale * GetDistance(position, last);
        total += length;
        texturePosition.m_x += length;
        SerializedVertex& vertex = vertices[*bend.m_outer];
        GetPosition(position, vertex.m_position, bend.m_depth);
        vertex.m_texturePosition = texturePosition;
        vertex.m_color = ColorInteger(bend.m_color);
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

void Frise::AddStillArc(Vector<u16>& indices, FriseBend& bend)
{
    u32 count;
    f32 angle, step, half;
    GetBendSteps(bend.m_config, *bend.m_next, count, angle, step, half, bend.m_run->m_unk10, *bend.m_direction);
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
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
        SerializedVertex& vertex = vertices[*bend.m_outer];
        GetPosition(bend.m_from, vertex.m_position, bend.m_depth);
        vertex.m_texturePosition = *bend.m_texture;
        vertex.m_color = ColorInteger(bend.m_color);
        indices.push_back(*bend.m_outer);
        indices.push_back(*bend.m_corner);
        indices.push_back(*bend.m_outer);
        ++*bend.m_outer;
    }
    bend.m_texture->m_x += step;
}

void Frise::AddStillTip(Vector<u16>& indices, FriseBend& bend)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    f32 before = GetTextureLength(SubtractPairs(bend.m_from, bend.m_tip), bend.m_next->m_angle, bend.m_run->m_unk10, *bend.m_direction);
    f32 after = before;
    if (!HasSameSize(*bend.m_edge, *bend.m_next))
        after = GetTextureLength(SubtractPairs(bend.m_to, bend.m_tip), bend.m_next->m_angle, bend.m_run->m_unk10, *bend.m_direction);
    CenterBend(bend, vertices[*bend.m_outer].m_texturePosition, before, after);
    *bend.m_outer = size;
    bend.m_texture->m_x += before;
    SerializedVertex& vertex = vertices[*bend.m_outer];
    GetPosition(bend.m_tip, vertex.m_position, bend.m_depth);
    vertex.m_texturePosition = *bend.m_texture;
    vertex.m_color = ColorInteger(bend.m_color);
    indices.push_back(*bend.m_outer);
    indices.push_back(*bend.m_corner);
    indices.push_back(*bend.m_outer);
    ++*bend.m_outer;
    bend.m_texture->m_x += after;
}

void Frise::AddStillBend(Vector<u16>& indices, FriseBend& bend)
{
    if (bend.m_next->m_angle == 0.0f)
        return;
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
        bend.m_color = m_geometry.m_stillVertices[*bend.m_outer].m_color.GetValue();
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
        bend.m_color = m_geometry.m_stillVertices[*bend.m_outer].m_color.GetValue();
    }
    indices.push_back(*bend.m_corner);
    indices.push_back(*bend.m_outer);
    if (bend.m_config->m_areBendsSmooth)
    {
        if (HasSameSize(*bend.m_edge, *bend.m_next))
            AddStillArc(indices, bend);
        else
            AddStillCurve(indices, bend);
    }
    else
        AddStillTip(indices, bend);
    SerializedVertex& vertex = m_geometry.m_stillVertices[*bend.m_outer];
    GetPosition(bend.m_to, vertex.m_position, bend.m_depth);
    vertex.m_texturePosition = *bend.m_texture;
    vertex.m_color = ColorInteger(bend.m_color);
    indices.push_back(*bend.m_outer);
}

void Frise::AddStillBends(FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 high, u32 low, u16& firstHigh, u16& firstLow, Vec2& highPosition, Vec2& lowPosition, f32& highRest, f32& lowRest, f32 direction)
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
                AddStillStart(config, *bend.m_edge, high, low, firstHigh, firstLow, highPosition, lowPosition, NULL);
            MoveTexture(run, *bend.m_edge, highPosition, lowPosition, direction, highRest, lowRest);
            Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
            u32 size = vertices.size();
            vertices.resize(size + 2);
            SerializedVertex& vertex0 = vertices[size];
            SerializedVertex& vertex1 = vertices[size + 1];
            if (Unk27BF78(*bend.m_next))
            {
                Vec2 lowCorner, highCorner;
                GetEndCorners(config, *bend.m_edge, lowCorner, highCorner, bend.m_next->m_point);
                GetLow(lowCorner, vertex0.m_position);
                GetHigh(highCorner, vertex1.m_position);
            }
            else
            {
                GetEndLow(*bend.m_edge, vertex0.m_position);
                GetEndHigh(*bend.m_edge, vertex1.m_position);
            }
            vertex0.m_texturePosition = lowPosition;
            vertex0.m_color = ColorInteger(low);
            vertex1.m_texturePosition = highPosition;
            vertex1.m_color = ColorInteger(high);
            AddQuad(indices, firstLow, firstHigh, bend.m_next->m_angle < 0.0f);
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
            AddStillEnd(*bend.m_edge, high, low, firstHigh, firstLow, highPosition, lowPosition);
        AddStillBend(indices, bend);
        bend.m_edge = bend.m_next;
    }
    if (Unk27BF78(*bend.m_edge))
        MoveTexture(run, *bend.m_edge, highPosition, lowPosition, direction, highRest, lowRest);
}

// The first two vertices of a strip
void Frise::AddStillStart(FriseConfig* config, const FriseEdge& edge, u32 high, u32 low, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition, const FriseEdge* previous)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    m_builder->m_unk34_0 = 1;
    firstLow = size;
    firstHigh = firstLow + 1;
    SerializedVertex& vertex0 = vertices[firstLow];
    SerializedVertex& vertex1 = vertices[firstHigh];
    if (previous && Unk27BF78(*previous))
    {
        Vec2 lowCorner, highCorner;
        GetStartCorners(config, edge, lowCorner, highCorner);
        GetLow(lowCorner, vertex0.m_position);
        GetHigh(highCorner, vertex1.m_position);
    }
    else
    {
        GetStartLow(edge, vertex0.m_position);
        GetStartHigh(edge, vertex1.m_position);
    }
    vertex0.m_texturePosition = lowPosition;
    vertex0.m_color = ColorInteger(low);
    vertex1.m_texturePosition = highPosition;
    vertex1.m_color = ColorInteger(high);
}

// The same where the edge ends
void Frise::AddStillEnd(const FriseEdge& edge, u32 high, u32 low, u16& firstHigh, u16& firstLow, const Vec2& highPosition, const Vec2& lowPosition)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    m_builder->m_unk34_0 = 1;
    u32 size = vertices.size();
    vertices.resize(size + 2);
    firstLow = size;
    firstHigh = firstLow + 1;
    SerializedVertex& vertex0 = vertices[firstLow];
    SerializedVertex& vertex1 = vertices[firstHigh];
    GetEndLow(edge, vertex0.m_position);
    vertex0.m_texturePosition = lowPosition;
    vertex0.m_color = ColorInteger(low);
    GetEndHigh(edge, vertex1.m_position);
    vertex1.m_texturePosition = highPosition;
    vertex1.m_color = ColorInteger(high);
}

// The strip of a run, with its picture going along the line
void Frise::Unk296C28(FriseConfig* config, const FriseEdges& edges, const FriseEdgeRun& run, Vector<u16>& indices, u32 startHigh, u32 startLow, u32 endHigh, u32 endLow, u16& firstHigh, u16& firstLow, Vec2& highPosition, Vec2& lowPosition, f32 direction)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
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
            u32 size = vertices.size();
            vertices.resize(size + 2);
            firstLow = size;
            firstHigh = firstLow + 1;
            SerializedVertex& vertex0 = vertices[firstLow];
            SerializedVertex& vertex1 = vertices[firstHigh];
            Vec2 lowCorner, highCorner;
            GetStartCorners(config, edge, lowCorner, highCorner);
            GetLow(lowCorner, vertex0.m_position);
            vertex0.m_texturePosition = lowPosition;
            vertex0.m_color = ColorInteger(startLow);
            GetHigh(highCorner, vertex1.m_position);
            vertex1.m_texturePosition = highPosition;
            vertex1.m_color = ColorInteger(startHigh);
        }
        if (!isAfterHole)
            AddStillStart(config, edge, endHigh, endLow, firstHigh, firstLow, highPosition, lowPosition, NULL);
    }
    AddStillBends(config, edges, run, indices, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, highRest, lowRest, direction);
    u32 index = (m_builder->m_edgeCount + run.m_first + run.m_count - 1) % m_builder->m_edgeCount;
    const FriseEdge& last = edges[index];
    if (!last.m_isCut && !Unk27BF78(last))
    {
        if (!m_builder->m_unk34_0)
        {
            const FriseEdge* previous = NULL;
            if (index || m_points.IsLoop())
            {
                u32 before = (index + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount;
                previous = &edges[before];
            }
            AddStillStart(config, last, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, previous);
        }
        Vec2 lowCorner = last.m_endLow;
        Vec2 highCorner = lowCorner + GetEndSide(last);
        if (index < m_builder->m_edgeCount - 1 || m_points.IsLoop())
        {
            const FriseEdge& next = edges[(index + 1) % m_builder->m_edgeCount];
            if (Unk27BF78(next))
                GetEndCorners(config, last, lowCorner, highCorner, next.m_point);
        }
        u32 size = vertices.size();
        vertices.resize(size + 2);
        SerializedVertex& vertex0 = vertices[size];
        SerializedVertex& vertex1 = vertices[size + 1];
        f32 length = direction * (last.m_unk44 * run.m_unk10);
        highPosition.m_x += length + highRest;
        lowPosition.m_x += length + lowRest;
        GetLow(lowCorner, vertex0.m_position);
        vertex0.m_texturePosition = lowPosition;
        vertex0.m_color = ColorInteger(endLow);
        GetHigh(highCorner, vertex1.m_position);
        vertex1.m_texturePosition = highPosition;
        vertex1.m_color = ColorInteger(endHigh);
        AddQuad(indices, firstLow, firstHigh, IsNegative(highRest - lowRest));
    }
}

// Connects the last two vertices with the two before them, and goes on from
// there. The direction of the diagonal depends on the colors
void Frise::AddQuad(Vector<u16>& indices, u16& low, u16& high, bbool isLeft)
{
    u16 count = m_geometry.m_stillVertices.size();
    indices.push_back(low);
    indices.push_back(high);
    CompareColors(isLeft, m_geometry.m_stillVertices[low].m_color.GetValue(), m_geometry.m_stillVertices[count - 2].m_color.GetValue());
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
void Frise::AddStillQuad(Vector<u16>& indices, const Vec2* positions, const Vec2* texturePositions, const u32* colors, bbool isFirst, const f32* depths)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + 4);
    u16 low = size;
    u16 high = low + 1;
    SerializedVertex& vertex0 = vertices[low];
    GetLow(positions[0], vertex0.m_position);
    vertex0.m_color = ColorInteger(colors[0]);
    vertex0.m_texturePosition = texturePositions[0];
    SerializedVertex& vertex1 = vertices[high];
    GetHigh(positions[1], vertex1.m_position);
    vertex1.m_color = ColorInteger(colors[1]);
    vertex1.m_texturePosition = texturePositions[1];
    SerializedVertex& vertex2 = vertices[low + 2];
    GetLow(positions[2], vertex2.m_position);
    vertex2.m_color = ColorInteger(colors[2]);
    vertex2.m_texturePosition = texturePositions[2];
    SerializedVertex& vertex3 = vertices[high + 2];
    GetHigh(positions[3], vertex3.m_position);
    vertex3.m_color = ColorInteger(colors[3]);
    vertex3.m_texturePosition = texturePositions[3];
    if (depths)
    {
        vertex0.m_position.m_z += depths[0];
        vertex1.m_position.m_z += depths[1];
        vertex2.m_position.m_z += depths[2];
        vertex3.m_position.m_z += depths[3];
    }
    AddQuad(indices, low, high, isFirst);
}

}  // namespace engine

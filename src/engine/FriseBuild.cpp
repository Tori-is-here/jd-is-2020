#pragma inline_depth(7)
#include "Frise.h"

#include "Engine.h"
#include "FriseConfig.h"
#include "HandleTable.h"
#include "PhysShape.h"

namespace engine {

void Frise::StartBuild(FriseConfig* config, s32 textureCount, bbool isLoading)
{
    m_geometry.Clear();
    DestroyFluid();
    Unk293FD4();
    Unk290CC0();
    Unk294A5C();
    Unk26E194();
    DestroyCollision();
    m_points.SetMaterial(config->m_path.GetId());
    m_builder = new (MemoryId_Frise) FriseBuilder;
    m_builder->m_isLoading = isLoading;
    if (m_unk114)
        m_builder->m_unkC = -1.0f;
    m_builder->m_unk34_1 = m_unk115;
    if (config->m_unk108)
        m_builder->m_unkC *= -1.0f;
    if (config->m_unk10C)
        m_builder->m_unk34_1 = !m_builder->m_unk34_1;
    m_builder->m_unk2C = config->m_unk100;
    m_builder->m_unk1C.m_x = config->m_unk124.m_x * m_unk138;
    m_builder->m_unk1C.m_y = config->m_unk124.m_y * m_unk138;
    m_builder->m_unk28 = config->m_unkE0;
    m_builder->m_unk24 = config->m_unkDC;
    for (s32 i = 0; i < textureCount; ++i)
    {
        const FriseConfig::Texture& texture = config->m_textures[i];
        if (texture.m_colorParts[3] != texture.m_unk68 && i != config->m_unk198)
        {
            m_builder->m_unk34_4 = 1;
            break;
        }
    }
    if (config->m_unk10C || (m_flip && !config->m_unkD4))
    {
        m_builder->m_unk34_3 = 1;
        m_builder->m_unkC *= -1.0f;
    }
    m_unk188 = 0.0f;
    m_unk18C = 0.0f;
}

void Frise::FinishBuild()
{
    m_unk19C_0 = 0;
    Matrix44 transform;
    GetTransform(transform);
    if (m_overlayMesh)
    {
        Unk294ACC();
        m_overlayMesh->m_mesh.SetTransform(transform);
    }
    if (m_stillMesh)
    {
        Unk290D30();
        m_stillMesh->m_mesh.SetTransform(transform);
    }
    if (m_movingMesh)
    {
        Unk294068();
        m_movingMesh->m_mesh.SetTransform(transform);
    }
    if (m_fluid)
        Unk286A10();
    UpdateBounds(Vec2Triple(reinterpret_cast<const Vec2&>(m_position), m_angle, m_scale, m_flip));
    if (m_collision)
    {
        for (u32 i = 0, count = m_collision->m_lines.size(); i < count; ++i)
            SetUpLine(m_collision->m_lines[i]);
        UpdateColliders();
    }
    m_geometry.Clear();
}

void Frise::Build(bbool isLoading)
{
    m_unk19C_0 = 0;
    m_points.UpdateLoop();
    m_points.UpdateEdges();
    DisableCollision();
    RemoveLine();
    FriseConfig* config = GetConfig();
    if (!config)
    {
        Unk26CF04();
        MoveParts();
        return;
    }
    u32 textureCount = config->m_textures.size();
    StartBuild(config, textureCount, isLoading);
    SetUpBuilder(config);
    m_geometry.m_stillIndices.resize(textureCount);
    m_geometry.m_movingIndices.resize(textureCount);
    FriseEdges edges;
    FriseEdgeRuns runs;
    FriseCollisionRuns lines;
    switch (config->m_kind)
    {
    case 0:
        Unk28E770(edges, runs);
        Unk29B804(runs);
        Unk284100(edges, runs, lines);
        break;
    case 1:
        Unk28846C(edges, runs);
        Unk284100(edges, runs, lines);
        break;
    case 2:
        Unk2838A4(edges, runs, 0.5f);
        Unk284100(edges, runs, lines);
        break;
    case 13:
        Unk2838A4(edges, runs, 0.25f);
        Unk284100(edges, runs, lines);
        break;
    case 6:
        Unk284210(edges, runs);
        Unk284100(edges, runs, lines);
        break;
    case 3:
        Unk27E454(edges, runs);
        Unk29B804(runs);
        Unk27FE98(edges, runs, lines);
        break;
    case 11:
        Unk2811F0(edges, runs);
        Unk29B804(runs);
        Unk27FE98(edges, runs, lines);
        break;
    case FriseConfig::Kind_Fluid:
        Unk2849C4(edges, runs);
        Unk286620(edges, runs, lines);
        Unk29B804(runs);
        m_builder->m_unk34_2 = 0;
        break;
    case FriseConfig::Kind_Unk7:
        Unk2849C0(edges, runs);
        Unk286568(edges, runs, lines);
        Unk29B804(runs);
        break;
    case 5:
        Unk2887F8(edges, runs);
        Unk29B804(runs);
        Unk28A208(edges, runs, lines);
        break;
    case 8:
        Unk2819F8(edges, runs, m_unk130);
        DestroyCollision();
        break;
    case 10:
        Unk28783C(edges, runs);
        DestroyCollision();
        break;
    case 9:
        m_geometry.m_stillIndices.resize(textureCount);
        Unk299C4C(edges);
        DestroyCollision();
        if (m_movingMesh)
            SinCos(m_movingMesh->m_unkA8, m_movingMesh->m_unkAC, config->m_wave.m_angle);
        break;
    case 12:
        Unk28BBAC(edges, runs);
        Unk28D350(edges, runs, lines);
        break;
    }
    Unk27D388(edges, runs);
    Unk2903B8(config);
    Unk290F98();
    Unk294D10();
    MakeLine(config);
    MoveParts();
    UpdateColliders();
    if (!isLoading)
        m_geometry.Clear();
    delete m_builder;
    m_builder = NULL;
}

s32 Frise::FindTexture(const FriseConfig* config) const
{
    for (s32 i = 0, count = config->m_textures.size(); i < count; ++i)
    {
        if (i == config->m_unk290 || i == config->m_unk198)
            continue;
        if (!config->m_textures[i].GetPath().IsDefault())
            return i;
    }
    return -1;
}

void Frise::SetUpBuilder(FriseConfig* config)
{
    m_builder->m_unk1C.m_x = LimitBelow(AbsSingle(m_builder->m_unk1C.m_x), 0.01f);
    m_builder->m_unk1C.m_y = LimitBelow(AbsSingle(m_builder->m_unk1C.m_y), 0.01f);
    m_builder->m_unk30 = 1.0f / m_builder->m_unk1C.m_x;
    if (0.0f != config->m_wave.m_unk0 && (0.0f != config->m_wave.m_unk18 || 0.0f != config->m_wave.m_unk1C))
    {
        m_builder->m_unk34_5 = 1;
        m_builder->m_unk10 = 0.0f;
        m_builder->m_unk14 = 0.0f;
        m_builder->m_unk18 = 0.0f;
        if (!config->m_wave.m_unk4)
            m_unk1A4 = 0.0f;
    }
}

void Frise::UpdateBounds(const Vec2Triple& transform)
{
    Aabb bounds(transform.m_position);
    for (u32 i = 0, count = m_points.GetSize(); i < count; ++i)
        bounds.Include(transform.Transform(m_points.GetPosition(i)));
    if (m_fluid)
    {
        bounds.Add(m_fluid->m_bounds);
        if (m_fluid->m_surface.m_object)
            m_fluid->m_surface.m_object->AddToBounds(m_fluid->m_bounds);
    }
    if (m_overlayMesh)
        bounds.Add(m_overlayMesh->m_bounds);
    if (m_stillMesh)
        bounds.Add(m_stillMesh->m_bounds);
    if (m_movingMesh)
        bounds.Add(m_movingMesh->m_bounds);
    if (m_collision)
    {
        for (u32 i = 0; i < m_collision->m_lines.size(); ++i)
            bounds.Add(m_collision->m_lines[i]->GetBounds());
    }
    if (m_line.GetPoints().GetSize())
        bounds.Add(m_line.GetBounds());
    m_drawnParameters.m_area = bounds;
    SetBounds(bounds);
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    if (config->m_unkDC || config->m_unkE0 || config->m_unkE4 || config->m_unkE8
        || config->m_unkEC || config->m_unkF0 || m_unk188 || m_unk18C)
    {
        f32 low = Min(0.0f, config->m_unkDC);
        f32 high = Max(0.0f, config->m_unkDC);
        low = Min(low, config->m_unkE0);
        high = Max(high, config->m_unkE0);
        low = Min(low, config->m_unkE4);
        high = Max(high, config->m_unkE4);
        low = Min(low, config->m_unkE8);
        high = Max(high, config->m_unkE8);
        low = Min(low, config->m_unkEC);
        high = Max(high, config->m_unkEC);
        low = Min(low, config->m_unkF0);
        low = Min(low, m_unk188);
        high = Max(high, config->m_unkF0);
        high = Max(high, m_unk18C);
        f32 scale = 0.5f * (m_scale.m_x + m_scale.m_y);
        f32 depth = m_position.m_z;
        SetBounds(Box(Vec3(bounds.GetMin().m_x, bounds.GetMin().m_y, low * scale + depth), Vec3(bounds.GetMax().m_x, bounds.GetMax().m_y, high * scale + depth)));
    }
}

void Frise::MakeLine(FriseConfig* config)
{
    if (!config->m_unk78.IsValid())
        return;
    u32 count = m_unk208.GetSize();
    if (!count)
    {
        u32 i = 0;
        count = m_points.GetSize();
        if (count)
        {
            for (; i < count; ++i)
                m_unk208.Add(m_points.GetPosition(i), -1);
        }
        m_unk208.SetLoop(m_points.GetLoop());
    }
    for (u32 i = 0; i < count; ++i)
    {
        Vec2 position = m_unk208.GetPosition(i);
        ToWorld(position);
        m_line.Add(position);
    }
    m_line.ChangeLoop(m_unk208.GetLoop());
    m_line.SetDepth(m_position.m_z);
    m_line.SetMaterial(config->m_path.GetId());
    m_line.SetChanged();
    m_line.Update();
    if (m_unk8_8)
        AddLine(config);
}

// What is known about a kind of ground
struct GameMaterial {
    u8 m_unk0[0x64];
    u32 m_group;
};

class GameMaterialList {
public:
    const GameMaterial* Find(const StringId& id);
};
extern GameMaterialList* g_gameMaterials;

// What a shape touches
struct LineContact {
    LineContact()
        : m_unk0(0), m_position(Vec2::c_zero), m_normal(Vec2::c_zero), m_unk18(Vec2::c_zero), m_index(-1), m_distance(-1.0f)
    {
    }

    u32 m_unk0;
    ObjectReference m_line;
    Vec2 m_position;
    Vec2 m_normal;
    Vec2 m_unk18;
    u32 m_index;
    f32 m_distance;
};

struct LineContactList {
    static const u32 c_capacity = 30;

    LineContactList() : m_size(0) {}
    void Clear() { m_size = 0; }

    LineContact m_contacts[c_capacity];
    u32 m_size;
};

// Joins the ends of lines that are at the same place. This version of the game
// can't look for the lines
void Frise::ConnectLines()
{
    if (!m_collision)
        return;
    for (Vector<PolyLine*>::Iterator i = m_collision->m_lines.begin(); i != m_collision->m_lines.end(); ++i)
    {
        PolyLine* line = *i;
        if (line->GetPoints().IsLoop())
            continue;
        u32 size = line->GetPoints().GetSize();
        LineContactList contacts;
        PhysShapeCircle circle(0.1f);
        if (!line->GetConnection().m_previous)
        {
            const Vec2& start = line->GetPoints().GetPosition(0);
            for (u32 j = 0; j < contacts.m_size; ++j)
            {
                const LineContact& contact = contacts.m_contacts[j];
                if (contact.m_index == 0xFFFFFFFF)
                    continue;
                PolyLine* other = static_cast<PolyLine*>(HandleTable::GetInstance()->Get(contact.m_line.GetIndex(), contact.m_line.GetThread(), contact.m_line.GetGeneration()));
                if (!other || other == line || !other->GetOwner() || other->GetConnection().m_next)
                    continue;
                u32 otherSize = other->GetPoints().GetSize();
                if (otherSize <= 1 || contact.m_index != otherSize - 2)
                    continue;
                Vec2 end = other->GetPoints().GetPosition(otherSize - 1);
                if (GetSquaredLength(start - end) < 0.010000001f)
                {
                    line->GetConnection().Connect(other, end);
                    break;
                }
            }
        }
        if (!line->GetConnection().m_next)
        {
            const Vec2& end = line->GetPoints().GetPosition(size - 1);
            contacts.Clear();
            for (u32 j = 0; j < contacts.m_size; ++j)
            {
                const LineContact& contact = contacts.m_contacts[j];
                if (contact.m_index != 0)
                    continue;
                PolyLine* other = static_cast<PolyLine*>(HandleTable::GetInstance()->Get(contact.m_line.GetIndex(), contact.m_line.GetThread(), contact.m_line.GetGeneration()));
                if (!other || other == line || !other->GetOwner())
                    continue;
                PolyLineConnection& connection = other->GetConnection();
                if (connection.m_previous)
                    continue;
                if (GetSquaredLength(end - other->GetPoints().GetPosition(0)) < 0.010000001f)
                {
                    connection.Connect(line, end);
                    break;
                }
            }
        }
    }
}

void Frise::CreateCollision()
{
    m_collision = new (MemoryId_Frise) FriseCollision;
}

// What a shape is made of. The physics engine is left out of this version
struct PhysColliderInfo {
    PhysColliderInfo() : m_unk0(1), m_position(Vec2::c_zero), m_angle(0.0f), m_scale(1.0f), m_group(1) {}

    u32 m_unk0;
    Vec2 m_position;
    f32 m_angle;
    f32 m_scale;
    Handle m_handle;  // of the line
    u32 m_group;
};

void Frise::CreateCollider(PolyLine* line)
{
    if (m_unk13C)
        line->SetShape(new (MemoryId_Physics) PhysShapeMovingPolyline(line));
    else
        line->SetShape(new (MemoryId_Physics) PhysShapePolyline(line));
    PhysColliderInfo info;
    info.m_handle = line->GetHandle();
    const GameMaterial* material = line->GetPoints().GetEdgeCount() ? g_gameMaterials->Find(line->GetPoints().GetMaterial(0)) : NULL;
    info.m_group = material && material->m_group ? material->m_group : 2;
    String8 name;
    line->SetCollider(NULL);
}

void Frise::CreateLines(u32 count)
{
    m_collision->m_lines.Reserve(count);
    for (u32 i = 0; i < count; ++i)
    {
        PolyLine* line = new (MemoryId_Frise) PolyLine;
        line->SetDepth(m_position.m_z);
        line->SetPoints(m_collision->m_points[i]);
        if (!m_builder->m_isLoading)
            SetUpLine(line);
        m_collision->m_lines.push_back(line);
    }
    if (m_unk8_8 && !m_unk19C_1)
        EnableCollision();
}

void Frise::SetUpLine(PolyLine* line)
{
    line->SetOwner(this);
    CreateCollider(line);
}

void Frise::CreateCollision(u32 count)
{
    m_collision = new (MemoryId_Frise) FriseCollision;
    m_collision->m_points.resize(count);
}

void Frise::DestroyCollision()
{
    if (!m_collision)
        return;
    for (u32 i = 0, count = m_collision->m_lines.size(); i < count; ++i)
        m_collision->m_lines[i]->Destroy();
    delete m_collision;
    m_collision = NULL;
}

inline void Frise::SetFirstMaterial(const FriseCollisionRun& run, PointList& line) const
{
    if (run.m_side != FriseCollisionRun::Side_Joined || !GetConfig())
        return;
    Path material;
    material = GetConfig()->m_firstMaterial;
    if (!material.IsDefault())
        line.SetMaterial(material.GetId(), line.GetSize() - 1);
}

inline void Frise::SetLastMaterial(const FriseCollisionRun& run, PointList& line) const
{
    if (run.m_side != FriseCollisionRun::Side_Joined || !GetConfig())
        return;
    Path material;
    material = GetConfig()->m_lastMaterial;
    if (!material.IsDefault())
        line.SetMaterial(material.GetId(), line.GetSize() - 1);
}

void Frise::FillLine(const FriseConfig* config, FrisePoints& points, FriseMaterialRanges& ranges, const FriseCollisionRun& run)
{
    if (points.GetSize() < 2)
        return;
    Vec2 last = Vec2::c_infinity;
    Vec2 secondLast = -Vec2::c_infinity;
    s32 rangeCount = ranges.size();
    PointList& line = m_collision->m_points[run.m_line];
    u32 count = line.GetSize();
    if (count)
    {
        last = line.GetPoints()[count - 1].m_position;
        if (count > 1)
            secondLast = line.GetPoints()[count - 2].m_position;
        SetFirstMaterial(run, line);
    }
    if (run.m_side ? !config->m_isReversed : config->m_isReversed)
    {
        for (s32 i = rangeCount - 1; i >= 0; --i)
        {
            FriseMaterialRange& range = ranges[i];
            if (!range.m_material.IsDefault())
            {
                for (s32 j = range.m_end - 1; j >= range.m_first; --j)
                    AddPointWithMaterial(config, line, points[j], last, secondLast, count, range.m_material);
                bbool isClosed = run.m_side == FriseCollisionRun::Side_Joined && line.GetSize();
                if (isClosed)
                {
                    SetLastMaterial(run, line);
                    Vec2 first = line.GetPosition(0);
                    AddPointWithMaterial(config, line, first, last, secondLast, count, range.m_material);
                }
            }
            else
            {
                for (s32 j = range.m_end - 1; j >= range.m_first; --j)
                    AddPoint(config, line, points[j], last, secondLast, count, range.m_material);
                bbool isClosed = run.m_side == FriseCollisionRun::Side_Joined && line.GetSize();
                if (isClosed)
                {
                    SetLastMaterial(run, line);
                    Vec2 first = line.GetPosition(0);
                    AddPoint(config, line, first, last, secondLast, count, range.m_material);
                }
            }
        }
    }
    else
    {
        for (s32 i = 0; i < rangeCount; ++i)
        {
            FriseMaterialRange& range = ranges[i];
            if (!range.m_material.IsDefault())
            {
                for (s32 j = range.m_first; j < range.m_end; ++j)
                    AddPointWithMaterial(config, line, points[j], last, secondLast, count, range.m_material);
                bbool isClosed = run.m_side == FriseCollisionRun::Side_Joined && line.GetSize();
                if (isClosed)
                {
                    SetLastMaterial(run, line);
                    Vec2 first = line.GetPosition(0);
                    AddPointWithMaterial(config, line, first, last, secondLast, count, range.m_material);
                }
            }
            else
            {
                for (s32 j = range.m_first; j < range.m_end; ++j)
                    AddPoint(config, line, points[j], last, secondLast, count, range.m_material);
                bbool isClosed = run.m_side == FriseCollisionRun::Side_Joined && line.GetSize();
                if (isClosed)
                {
                    SetLastMaterial(run, line);
                    Vec2 first = line.GetPosition(0);
                    AddPoint(config, line, first, last, secondLast, count, range.m_material);
                }
            }
        }
    }
}

bbool Frise::IsOnLine(const Vec2& position, const Vec2& x, const Vec2& origin, f32 distance) const
{
    Vec2 normal = GetNormal(position - origin);
    normal.Normalize();
    if (AbsSingle(Dot(normal, x - origin)) > distance)
        return 0;
    return 1;
}

// If the line doesn't turn at the last point
inline bbool Frise::MoveLastPoint(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, const Vec2& secondLast, const u32& count, Path& material) const
{
    u32 size = count;
    if (size < 2)
        return 0;
    if (!IsOnLine(position, last, secondLast, config->m_unk170))
        return 0;
    line.SetPosition(position, size - 1);
    line.SetMaterial(material.GetId(), size - 1);
    last = position;
    return 1;
}

bbool Frise::AddPoint(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, Vec2& secondLast, u32& count, Path& material) const
{
    if (GetSquaredLength(position - last) < 0.010000001f)
        return 0;
    if (MoveLastPoint(config, line, position, last, secondLast, count, material))
        return 0;
    line.Add(position, -1);
    ++count;
    secondLast = last;
    last = position;
    return 1;
}

void Frise::AddPointWithMaterial(const FriseConfig* config, PointList& line, const Vec2& position, Vec2& last, Vec2& secondLast, u32& count, Path& material) const
{
    if (AddPoint(config, line, position, last, secondLast, count, material))
        line.SetMaterial(material.GetId(), count - 1);
}

// Removes the lines without an edge, and closes those that end where they start
inline bool IsNear(const f32& a, const f32& b, f32 tolerance) { return AbsSingle(a - b) <= tolerance; }
inline bool IsNear(const Vec2& a, const Vec2& b, f32 tolerance)
{
    return IsNear(a.m_x, b.m_x, tolerance) && IsNear(a.m_y, b.m_y, tolerance);
}
void Frise::CloseLines()
{
    if (!m_collision)
        return;
    u32 count = m_collision->m_points.size();
    for (u32 i = 0; !(i >= count);)
    {
        u32 size = m_collision->m_points[i].GetSize();
        if (size < 2)
        {
            m_collision->m_points.Erase(m_collision->m_points.begin() + i, 1);
            --count;
            continue;
        }
        PointList& line = m_collision->m_points[i];
        if (IsNear(line.GetPosition(0), line.GetPosition(size - 1), 0.1f))
            line.SetLoop(1);
        ++i;
    }
    if (!count)
        DestroyCollision();
    else
        CreateLines(count);
}

inline bbool Frise::IsSolid(const FriseConfig* config, const FriseEdge& edge, s32 texture) const
{
    if (texture == -1)
        return config->m_isSolid;
    if (config->m_kind == FriseConfig::Kind_Fluid || config->m_kind == FriseConfig::Kind_Unk7)
        return config->m_textures[texture].m_isSolid && Unk27BF78(edge);
    return config->m_textures[texture].m_isSolid;
}

void Frise::FindFirstEdge(const FriseConfig* config, const FriseEdges& edges, const FriseEdgeRuns& runs, u32& run, u32& edge) const
{
    if (!m_points.IsLoop())
        return;
    u32 count = runs.size();
    if (!IsSolid(config, edges.begin()[runs[run].m_first], runs[run].m_texture) || FindHole(edges, runs[run], run, edge, count))
        return;
    u32 i = runs.size() - 1;
    while (i && IsSolid(config, edges[runs[i].m_first], runs[i].m_texture))
    {
        run = i;
        if (FindHole(edges, runs[run], run, edge, count))
            return;
        --i;
    }
}

bbool Frise::FindHole(const FriseEdges& edges, const FriseEdgeRun& run, u32& firstRun, u32& firstEdge, u32 runCount) const
{
    s32 last = run.m_count - 1;
    for (s32 i = last; i >= 0; --i)
    {
        if (IsHole(edges[(run.m_first + i) % m_builder->m_edgeCount]))
        {
            if (i == last)
                firstRun = (firstRun + 1) % runCount;
            else
                firstEdge = i + 1;
            return 1;
        }
    }
    return 0;
}

void Frise::StartLine(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRun& line, u32 run, u32 edge, u32 offset) const
{
    line.m_run = run;
    line.m_runCount = 1;
    line.m_edge = edge;
    line.m_edgeCount = 1;
    line.m_offset = offset;
    line.m_previousHeight = -1.0f;
    line.m_nextHeight = -1.0f;
    if (!offset && (m_points.IsLoop() || run))
    {
        u32 count = runs.size();
        line.m_previousHeight = GetCollisionHeight(config, runs[(run + count - 1) % count], line);
    }
}

inline void Frise::EndLine(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRuns& lines, FriseCollisionRun& line, u32 lastRun, bbool& isOpen, u32 rest) const
{
    if (!isOpen)
        return;
    isOpen = 0;
    line.m_line = lines.size();
    line.m_rest = rest;
    if (!rest)
    {
        u32 count = runs.size();
        if (m_points.IsLoop() || lastRun != count - 1)
            line.m_nextHeight = GetCollisionHeight(config, runs[(lastRun + 1) % count], line);
    }
    lines.push_back(line);
}

// The edge starts a line, or is the next part of it
inline void Frise::AddEdge(const FriseConfig* config, const FriseEdgeRuns& runs, FriseCollisionRun& line, u32 run, u32 edge, u32 offset, u32& lastRun, bbool& isOpen) const
{
    if (isOpen)
    {
        ++line.m_edgeCount;
        if (lastRun != run)
        {
            lastRun = run;
            ++line.m_runCount;
        }
    }
    else
    {
        lastRun = run;
        isOpen = 1;
        StartLine(config, runs, line, run, edge, offset);
    }
}

// Returns whether there are any
bbool Frise::FindLines(const FriseEdges& edges, const FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    u32 count = runs.size();
    const FriseConfig* config = GetConfig();
    if (!config->m_isSolid || !count)
    {
        DestroyCollision();
        return 0;
    }
    u32 first = 0;
    u32 offset = 0;
    FindFirstEdge(config, edges, runs, first, offset);
    u32 firstOffset = offset;
    bbool isOpen = 0;
    u32 lastRun = 0;
    FriseCollisionRun line;
    for (u32 i = 0; i < count; ++i)
    {
        u32 index = (first + i) % count;
        const FriseEdgeRun& run = runs[index];
        if (IsSolid(config, edges[run.m_first], run.m_texture))
        {
            for (u32 j = offset; j < run.m_count; ++j)
            {
                u32 edge = (run.m_first + j) % m_builder->m_edgeCount;
                if (IsHole(edges[edge]))
                {
                    if (!j)
                        EndLine(config, runs, lines, line, lastRun, isOpen, 0);
                    else
                        EndLine(config, runs, lines, line, lastRun, isOpen, run.m_count - j);
                }
                else
                    AddEdge(config, runs, line, index, edge, j, lastRun, isOpen);
            }
        }
        else
            EndLine(config, runs, lines, line, lastRun, isOpen, 0);
        offset = 0;
    }
    const FriseEdgeRun& run = runs[first];
    if (IsSolid(config, edges[run.m_first], run.m_texture))
    {
        for (u32 j = 0; j < firstOffset; ++j)
        {
            u32 edge = (run.m_first + j) % m_builder->m_edgeCount;
            if (IsHole(edges[edge]))
            {
                if (!j)
                    EndLine(config, runs, lines, line, lastRun, isOpen, 0);
                else
                    EndLine(config, runs, lines, line, lastRun, isOpen, run.m_count - j);
            }
            else
                AddEdge(config, runs, line, first, edge, j, lastRun, isOpen);
        }
    }
    EndLine(config, runs, lines, line, lastRun, isOpen, 0);
    u32 lineCount = lines.size();
    if (!lineCount)
    {
        DestroyCollision();
        return 0;
    }
    if (config->m_secondSide)
        lineCount = AddSecondSide(lines, config);
    CreateCollision(lineCount);
    TurnRuns(const_cast<FriseEdgeRuns&>(runs), lines);
    return 1;
}

// A single run around the shape starts where the first line does
void Frise::TurnRuns(FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (!m_points.IsLoop())
        return;
    if (runs.size() > 1)
        return;
    u32 count = lines.size();
    for (u32 i = 0; i < count; ++i)
    {
        u32 shift = m_builder->m_edgeCount - lines[i].m_offset;
        if (shift < lines[i].m_rest)
        {
            for (u32 j = 0; j < count; ++j)
            {
                FriseCollisionRun& line = lines[j];
                line.m_offset = (line.m_offset + shift) % m_builder->m_edgeCount;
                line.m_rest = (m_builder->m_edgeCount + (line.m_rest - shift)) % m_builder->m_edgeCount;
            }
            FriseEdgeRun& run = runs[0];
            run.m_first = (m_builder->m_edgeCount + (run.m_first - shift)) % m_builder->m_edgeCount;
            return;
        }
    }
}

const Path* Frise::GetCollisionMaterial(const FriseConfig* config, s32 texture) const
{
    if (texture > -1)
    {
        const Path& material = config->m_textures[texture].m_collisionMaterial;
        if (!material.IsDefault())
            return &material;
    }
    if (config->m_path.IsDefault())
        return NULL;
    return &config->m_path;
}

inline f32 GetRawCollisionHeight(const FriseConfig* config, s32 texture)
{
    if (texture == -1)
        return config->m_collisionHeight;
    return config->m_textures[texture].m_collisionHeight;
}
f32 Frise::GetCollisionHeight(const FriseConfig* config, const FriseEdgeRun& run, const FriseCollisionRun& line) const
{
    f32 height = Clamp(GetRawCollisionHeight(config, run.m_texture), 0.0f, 1.0f);
    if (line.m_side)
        height = 1.0f - height;
    return height;
}

void Frise::MakeLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines)
{
    if (!GetConfig())
        return;
    const FriseConfig* config = GetConfig();
    FrisePoints points;
    points.Reserve((m_builder->m_edgeCount + 1) * 3);
    const FriseEdgeRun* previous = NULL;
    f32 previousHeight = -1.0f;
    s32 runCount = runs.size();
    s32 count = lines.size();
    for (u32 i = 0; i < count; ++i)
    {
        const FriseCollisionRun& line = lines[i];
        const FriseEdgeRun& firstRun = runs[line.m_run];
        f32 height = GetCollisionHeight(config, firstRun, line);
        FriseMaterialRanges ranges;
        const Path* material = GetCollisionMaterial(config, firstRun.m_texture);
        FriseMaterialRange range;
        range.m_first = 0;
        if (material)
            range.m_material = *material;
        u32 offset = line.m_offset;
        if (-1.0f != line.m_previousHeight && line.m_previousHeight != height)
            Unk299144(points, edges, line.m_edge, height, line.m_previousHeight);
        else
            AddFirstPoints(config, edges, points, edges[line.m_edge], line.m_edge, line, height);
        for (u32 j = 0; j < line.m_runCount; ++j)
        {
            const FriseEdgeRun& run = runs[(j + line.m_run) % runCount];
            height = GetCollisionHeight(config, run, line);
            if (previous)
            {
                u32 size = points.GetSize();
                Unk298AC0(config, points, edges, *previous, run, 1, height, previousHeight);
                const Path* next = GetCollisionMaterial(config, run.m_texture);
                if (next)
                {
                    range.m_end = size + Max<s32>(0, points.GetSize() - size - 2);
                    ranges.push_back(range);
                    range.m_first = range.m_end;
                    range.m_material = *next;
                }
            }
            u32 rest = 0;
            if (j == line.m_runCount - 1)
                rest = line.m_rest;
            if (config->m_unk174)
                Unk297A64(config, points, edges, run, offset, rest, 1, height, config->m_unk178);
            else
                Unk297C28(config, points, edges, run, offset, rest, 1, height);
            previousHeight = height;
            previous = &run;
            offset = 0;
        }
        u32 last = (line.m_edge + line.m_edgeCount + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount;
        if (-1.0f != line.m_nextHeight && line.m_nextHeight != height)
            Unk299368(points, edges, last, height, line.m_nextHeight);
        else
            AddLastPoints(config, points, edges, last, line, height);
        range.m_end = points.GetSize();
        ranges.push_back(range);
        FillLine(config, points, ranges, line);
        points.Clear();
        previous = NULL;
    }
}

// The ends of lines that are not connected to another one
void Frise::FindLooseEnds(const Vector<Frise*>& frises, SmallVector<PolyLine*, 1, 5>& lines)
{
    u32 count = frises.size();
    for (u32 i = 0; i < count; ++i)
    {
        const Vector<PolyLine*>* friseLines = frises[i]->GetLines();
        if (!friseLines)
            continue;
        u32 lineCount = friseLines->size();
        for (u32 j = 0; j < lineCount; ++j)
        {
            PolyLine* line = (*friseLines)[j];
            if (!line->GetPoints().IsLoop() && (!line->GetConnection().m_previous || !line->GetConnection().m_next))
                lines.Add(line);
        }
    }
}

// Connects the lines again as they were when they were saved
void Frise::Unk277F48(const Vector<Frise*>& frises)
{
    SmallVector<PolyLine*, 1, 5> lines;
    FindLooseEnds(frises, lines);
    for (u32 i = 0; i < lines.GetSize(); ++i)
    {
        PolyLine* line = lines[i];
        if (line->GetConnection().m_index != 0xFFFFFFFF)
            line->GetConnection().Connect(lines[line->GetConnection().m_index]);
    }
}

Vec2 Frise::GetPointBetween(const FriseConfig::Texture& texture, const FriseCollisionRun& line, const FriseEdge& edge, const FriseEdge& previous, f32 height, f32 previousHeight) const
{
    if (edge.m_angle > 0.0f)
    {
        if (FLT_MAX != texture.m_unk38.m_x)
        {
            Vec2 offset = texture.m_unk38;
            if (line.m_side)
                offset.m_y = 1.0f - offset.m_y;
            Vec2 corner = GetCorner(edge, offset.m_y);
            if (texture.m_unk2C)
                corner += edge.m_normal * offset.m_x * edge.m_startSize;
            else
                corner += previous.m_normal * offset.m_x * previous.m_endSize;
            return corner;
        }
    }
    else if (FLT_MAX != texture.m_unk30.m_x)
    {
        Vec2 offset = texture.m_unk30;
        if (line.m_side)
            offset.m_y = 1.0f - offset.m_y;
        Vec2 corner = GetCorner(edge, 1.0f - offset.m_y);
        if (texture.m_unk28)
            corner -= edge.m_normal * offset.m_x * edge.m_startSize;
        else
            corner -= previous.m_normal * offset.m_x * previous.m_endSize;
        return corner;
    }
    if (height == previousHeight || -1.0f == previousHeight)
        return GetCorner(edge, height);
    Vec2 end, start, between;
    Unk299000(end, start, between, edge, previous, height, previousHeight);
    return between;
}

void Frise::AddPointsBetween(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, const FriseCollisionRun& line, u32 unk, f32 height, f32 previousHeight) const
{
    const FriseEdge& edge = edges[run.m_first];
    const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
    const FriseConfig::Texture& texture = config->m_textures[run.m_texture];
    Vec2 end = GetEnd(previous, previousHeight);
    Vec2 start = GetStart(edge, height);
    Vec2 between = GetPointBetween(texture, line, edge, previous, height, previousHeight);
    if (unk == 1)
    {
        points.Add(between);
        points.Add(start);
    }
    else if (unk == 0)
    {
        points.Add(end);
        points.Add(between);
    }
    else
    {
        points.Add(end);
        points.Add(between);
        points.Add(start);
    }
}

void Frise::AddFirstPoints(const FriseConfig* config, const FriseEdges& edges, FrisePoints& points, const FriseEdge& edge, u32 index, const FriseCollisionRun& line, f32 height) const
{
    if ((index || m_points.IsLoop()) && IsHole(edges[(index + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount]))
        Unk299A74(config, points, edge, height);
    else if (0.0f == edge.m_angle)
    {
        if (FLT_MAX != config->m_unk158.m_x)
        {
            Vec2 offset = config->m_unk158;
            if (line.m_side)
                offset.m_y = 1.0f - offset.m_y;
            points.Add(edge.m_startLow - edge.m_direction * offset.m_x * edge.m_startSize + edge.m_normal * offset.m_y * edge.m_startSize);
        }
        if (FLT_MAX != config->m_unk160.m_x)
        {
            Vec2 offset = config->m_unk160;
            if (line.m_side)
                offset.m_y = 1.0f - offset.m_y;
            points.Add(edge.m_startLow - edge.m_direction * offset.m_x * edge.m_startSize + edge.m_normal * offset.m_y * edge.m_startSize);
        }
        points.Add(GetStart(edge, height));
    }
    else
    {
        points.Add(GetCorner(edge, height));
        points.Add(GetStart(edge, height));
    }
}

void Frise::AddLastPoints(const FriseConfig* config, FrisePoints& points, const FriseEdges& edges, u32 index, const FriseCollisionRun& line, f32 height) const
{
    const FriseEdge& edge = edges[index];
    u32 next;
    if (m_points.IsLoop())
        next = (index + 1) % m_builder->m_edgeCount;
    else if (index == m_builder->m_edgeCount - 1)
    {
        points.Add(GetEnd(edge, height));
        if (FLT_MAX != config->m_unk160.m_x)
        {
            Vec2 offset = config->m_unk160;
            if (line.m_side)
                offset.m_y = 1.0f - offset.m_y;
            points.Add(edge.m_endLow + edge.m_direction * offset.m_x * edge.m_endSize + edge.m_normal * offset.m_y * edge.m_endSize);
        }
        if (FLT_MAX != config->m_unk158.m_x)
        {
            Vec2 offset = config->m_unk158;
            if (line.m_side)
                offset.m_y = 1.0f - offset.m_y;
            points.Add(edge.m_endLow + edge.m_direction * offset.m_x * edge.m_endSize + edge.m_normal * offset.m_y * edge.m_endSize);
        }
        return;
    }
    else
        next = index + 1;
    const FriseEdge& nextEdge = edges[next];
    if (IsHole(nextEdge))
        Unk299B5C(config, points, edge, nextEdge.m_point, height);
    else if (0.0f == nextEdge.m_angle)
        points.Add(GetStart(nextEdge, height));
    else
    {
        points.Add(GetEnd(edge, height));
        points.Add(GetCorner(nextEdge, height));
    }
}

// Returns the number of lines
u32 Frise::AddSecondSide(FriseCollisionRuns& lines, const FriseConfig* config) const
{
    u32 count = lines.size();
    if (m_points.IsLoop() && count == 1 && m_builder->m_edgeCount == lines[0].m_edgeCount)
    {
        FriseCollisionRun line = lines[0];
        line.m_side = FriseCollisionRun::Side_Joined;
        line.m_line = count;
        Flip(line);
        lines.push_back(line);
        return 2;
    }
    if (config->m_secondSide == 1)
    {
        for (u32 i = 0; i < count; ++i)
        {
            FriseCollisionRun line = lines[i];
            line.m_side = FriseCollisionRun::Side_Second;
            line.m_line = count + i;
            Flip(line);
            lines.push_back(line);
        }
        return count * 2;
    }
    for (u32 i = 0; i < count; ++i)
    {
        FriseCollisionRun line = lines[i];
        line.m_side = FriseCollisionRun::Side_Joined;
        Flip(line);
        lines.push_back(line);
    }
    return count;
}

void Frise::Flip(FriseCollisionRun& line) const
{
    if (-1.0f != line.m_previousHeight)
        line.m_previousHeight = 1.0f - line.m_previousHeight;
    if (-1.0f != line.m_nextHeight)
        line.m_nextHeight = 1.0f - line.m_nextHeight;
}

}  // namespace engine

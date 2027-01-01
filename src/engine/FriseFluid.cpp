#include "Frise.h"

namespace engine {

void Frise::DestroyFluid()
{
    if (m_fluid)
    {
        m_fluid->m_surface.Clear();
        delete m_fluid;
        m_fluid = NULL;
    }
}

void Frise::CreateFluid()
{
    FriseConfig* config = GetConfig();
    m_fluid = new (MemoryId_Frise) FriseFluid;
    m_fluid->m_surface.SetFrise(this);
    m_fluid->m_surface.m_unk60 = config->m_collision.m_isSolid;
    m_fluid->m_surface.SetParts(config->m_fluid.m_fluidParts);
    m_fluid->m_surface.m_unk64 = config->m_fluid.m_unk254;
    if (config->m_fluid.m_front.m_isUsed)
    {
        f32 depth = config->m_fluid.m_front.m_unk10 - config->m_fluid.m_front.m_unk8;
        m_unk188 = Min(m_unk188, depth);
        m_unk18C = Max(m_unk18C, depth);
    }
    if (config->m_fluid.m_back.m_isUsed)
    {
        f32 depth = config->m_fluid.m_back.m_unk10 + config->m_fluid.m_back.m_unk8;
        m_unk188 = Min(m_unk188, depth);
        m_unk18C = Max(m_unk18C, depth);
    }
}

void Frise::Unk2849C0(FriseEdges& edges, FriseEdgeRuns& runs) { Unk2849C4(edges, runs); }

void Frise::Unk2849C4(FriseEdges& edges, FriseEdgeRuns& runs)
{
    m_points.ResetScale();
    MakeEdges(edges);
    m_builder->m_unk8 = 0.25f;
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeFluidRuns(edges, runs))
        return;
    if (!Unk29B6CC(edges, runs))
        return;
    CreateFluid();
    AddFluid(edges, runs);
    UpdateFluid(Vec2Triple(GetPosition2(), m_angle, m_scale, m_flip));
    AddFluidOutline(edges);
    MakeFillBorder(edges);
}

// Each edge has its own one. Returns whether they have a texture
bbool Frise::MakeFluidRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return 0;
    runs.Reserve(m_builder->m_edgeCount);
    FriseEdgeRun run;
    run.m_texture = FindTexture(config);
    if (run.m_texture == -1)
    {
        run.m_count = m_builder->m_edgeCount;
        runs.push_back(run);
        return 0;
    }
    run.m_count = 1;
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        run.m_first = i;
        runs.push_back(run);
    }
    return 1;
}

// Next to a gap, the side of a fluid is at a right angle to its edge
static inline void Straighten(Vec2& low, const Vec2& high, const Vec2& direction)
{
    low = low + direction * Dot(SubtractPairs(high, low), direction);
}

// Makes the sides of the fluid, one for all edges between two gaps
void Frise::AddFluid(const FriseEdges& edges, const FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config || runs[0].m_texture == -1)
        return;
    s32 first = FindFluid(edges);
    if (first == -1)
        return;
    FriseConfig::Texture& texture = config->m_textures[runs[0].m_texture];
    f32 high, low;
    f32 start = 0.0f;
    if (m_builder->m_unk34_1)
    {
        high = start + m_unk118;
        low = m_unk110;
    }
    else
    {
        high = m_unk110;
        low = m_unk110 + m_unk118;
    }
    f32 position = Unk29B348();
    for (s32 i = 0; i < first; ++i)
        position += m_builder->m_unkC * (edges[s32(i)].m_unk44 * runs[s32(i)].m_unk10);

    const FriseEdge& edge = edges[first];
    FluidSide side;
    const Material& material = texture.m_material;
    u32 flags = FluidSide::Flag_Unk1 | FluidSide::Flag_Unk2;
    side.m_material = material;
    if (m_shader)
        side.m_material.SetShader(m_shader);
    side.m_unk16C = texture.m_speed;
    side.m_depth = m_position.m_z;
    side.m_unk248.m_x = config->m_fluid.m_unk218.m_x;
    side.m_unk248.m_y = config->m_fluid.m_unk218.m_y;
    side.m_unk248.m_z = config->m_fluid.m_unk218.m_z;
    side.m_unk254 = config->m_fluid.m_unk224;
    side.m_outline.m_index = first;
    side.m_corners[0] = edge.m_low;
    side.m_corners[1] = edge.m_high;
    if (!HasFluidBefore(edges, first))
        Straighten(side.m_corners[0], side.m_corners[1], edge.m_direction);
    const Vec2& textureLow = Vec2(position, low);
    side.m_texturePositions[0] = textureLow;
    const Vec2& textureHigh = Vec2(position, high);
    side.m_texturePositions[1] = textureHigh;
    side.m_texturePositions[2].m_y = low;
    side.m_texturePositions[3].m_y = high;
    if (config->m_collision.m_isSolid && !IsHole(edge))
    {
        flags |= FluidSide::Flag_Solid;
        side.m_lines[0].m_index = 0;
        side.m_lines[1].m_index = 0;
    }
    else
    {
        side.m_lines[0].m_index = -1;
        side.m_lines[1].m_index = -1;
    }
    position += m_builder->m_unkC * (edge.m_unk44 * runs[first].m_unk10);

    FluidSurface& surface = m_fluid->m_surface;
    Vector<FluidSide>& sides = surface.m_sides;
    bbool isOpen = 1;
    for (u32 i = first + 1; i < m_builder->m_edgeCount; ++i)
    {
        const FriseEdge& edge = edges[i];
        if (isOpen)
        {
            isOpen = 0;
            side.m_corners[2] = edge.m_low;
            side.m_corners[3] = edge.m_high;
            if (!HasFluid(edge))
                Straighten(side.m_corners[2], side.m_corners[3], edges[side.m_outline.m_index].m_direction);
            side.m_texturePositions[2].m_x = position;
            side.m_texturePositions[3].m_x = position;
            side.UpdateShape(config, flags);
            sides.push_back(side);
        }
        if (HasFluid(edge))
        {
            isOpen = 1;
            flags = FluidSide::Flag_Unk1 | FluidSide::Flag_Unk2;
            side.m_corners[0] = edge.m_low;
            side.m_corners[1] = edge.m_high;
            if (!HasFluidBefore(edges, i))
                Straighten(side.m_corners[0], side.m_corners[1], edge.m_direction);
            side.m_texturePositions[0].m_x = position;
            side.m_texturePositions[1].m_x = position;
            side.m_outline.m_index = i;
            if (config->m_collision.m_isSolid && !IsHole(edge))
            {
                flags |= FluidSide::Flag_Solid;
                side.m_lines[0].m_index = 0;
                side.m_lines[1].m_index = 0;
            }
            else
            {
                side.m_lines[0].m_index = -1;
                side.m_lines[1].m_index = -1;
            }
        }
        position += m_builder->m_unkC * (edge.m_unk44 * runs[i].m_unk10);
    }
    if (isOpen)
    {
        if (m_points.IsLoop())
        {
            const FriseEdge& edge = edges[0];
            side.m_corners[2] = edge.m_low;
            side.m_corners[3] = edge.m_high;
            if (!HasFluid(edge))
                Straighten(side.m_corners[2], side.m_corners[3], edges[side.m_outline.m_index].m_direction);
        }
        else
        {
            const FriseEdge& edge = edges[m_builder->m_edgeCount - 1];
            side.m_corners[2] = edge.m_endLow;
            side.m_corners[3] = edge.m_endHigh;
        }
        side.m_texturePositions[2].m_x = position;
        side.m_texturePositions[3].m_x = position;
        side.UpdateShape(config, flags);
        sides.push_back(side);
    }
    SetFluidColors(texture, sides);
    m_fluid->m_surface.MakeLayers(config->m_fluid.m_unk210, config->m_fluid.m_unk214, config->m_fluid.m_front.m_isUsed || config->m_fluid.m_back.m_isUsed);
    f32 depth = 0.0f;
    if (config->m_fluid.m_front.m_isUsed)
        depth += config->m_fluid.m_front.m_unk8;
    if (config->m_fluid.m_back.m_isUsed)
        depth += config->m_fluid.m_back.m_unk8;
    if (config->m_fluid.m_front.m_isUsed)
        m_fluid->m_surface.AddLayers(-1, config->m_fluid.m_front.m_unk8, depth, config->m_fluid.m_front.m_unkC, config->m_fluid.m_front.m_unk10, config->m_fluid.m_front.m_unk4);
    if (config->m_fluid.m_back.m_isUsed)
        m_fluid->m_surface.AddLayers(1, config->m_fluid.m_back.m_unk8, depth, config->m_fluid.m_back.m_unkC, config->m_fluid.m_back.m_unk10, config->m_fluid.m_back.m_unk4);
    m_fluid->m_surface.UpdateBounds(m_fluid->m_localBounds);
}

static inline bbool IsNear(const f32& a, const f32& b, f32 tolerance) { return AbsSingle(a - b) <= tolerance; }

static inline bbool IsNearBy(const Vec2& a, const Vec2& b)
{
    bbool result = IsNear(a.m_x, b.m_x, 0.00001f);
    if (result)
        result = IsNear(a.m_y, b.m_y, 0.00001f);
    return result;
}

// Those of the first part depend on whether there is a gap next to the side
void Frise::SetFluidColors(FriseConfig::Texture& texture, Vector<FluidSide>& sides)
{
    u32 startLow, startHigh, endHigh, endLow;
    Unk28FB64(texture, startHigh, startLow, endHigh, endLow, 1);
    FriseConfig* config = GetConfig();
    u32 count = sides.size();
    u32 previous = count - 1;
    for (u32 i = 0; i < count; ++i)
    {
        FluidSide& side = sides[i];
        FluidSide& last = sides[previous];
        previous = i;
        if (IsNearBy(side.m_corners[0], last.m_corners[2]))
        {
            side.m_colors[0] = ColorInteger(startLow);
            side.m_colors[1] = ColorInteger(startHigh);
        }
        else
        {
            side.m_colors[0] = ColorInteger(endLow);
            side.m_colors[1] = ColorInteger(endHigh);
        }
        for (u32 j = 1; j < config->m_fluid.m_fluidParts.size(); ++j)
        {
            u32 color = j * 4;
            side.m_colors[color] = side.m_colors[color + 1] = side.m_colors[color + 2] = side.m_colors[color + 3] = ColorInteger(config->m_fluid.m_fluidParts[j].m_color);
        }
        last.m_colors[2] = side.m_colors[0];
        last.m_colors[3] = side.m_colors[1];
    }
    // One that is alone
    for (u32 i = 0; i < count; ++i)
    {
        FluidSide& side = sides[i];
        if (side.m_colors[0] == ColorInteger(endLow) && side.m_colors[2] == ColorInteger(endLow))
        {
            side.m_colors[2] = ColorInteger(startLow);
            side.m_colors[3] = ColorInteger(startHigh);
        }
    }
}

void Frise::Unk286568(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (FindLines(edges, runs, lines))
        MakeLines(edges, runs, lines);
    FriseConfig* config = GetConfig();
    if (!config || !config->m_collision.m_isSolid)
        return;
    for (u32 i = 0; i < config->m_fluid.m_unk264; ++i)
        AddFluidLines(config, i);
    CloseLines();
}

void Frise::Unk286620(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (FindLines(edges, runs, lines))
        MakeLines(edges, runs, lines);
    FriseConfig* config = GetConfig();
    if (!config || !config->m_collision.m_isSolid)
        return;
    AddFluidLines(config, 0);
    CloseLines();
}

// The second line of each side goes in the other direction
void Frise::AddFluidLines(FriseConfig* config, u32 line)
{
    FriseFluid* fluid = m_fluid;
    if (!fluid)
        return;
    s32 count = fluid->m_surface.m_sides.size();
    const StringId& material = config->m_path.GetId();
    s32 end, step, i;
    if (line)
    {
        i = count - 1;
        end = -1;
        step = -1;
    }
    else
    {
        i = 0;
        end = count;
        step = 1;
    }
    for (; i != end; i += step)
    {
        FluidSide& side = fluid->m_surface.m_sides[i];
        FluidLine& sideLine = side.m_lines[line];
        if (sideLine.m_index == -1)
            continue;
        if (!m_collision)
            CreateCollision();
        sideLine.m_index = m_collision->m_points.size();
        PointList points;
        side.AddPoints(points, 4, line);
        points.SetMaterial(material);
        m_collision->m_points.push_back(points);
    }
}

// The shape of the frieze with its fluid
void Frise::AddFluidOutline(const FriseEdges& edges)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    if (!(config->m_unk78 == 0x4B05AAA2))
        return;
    FriseFluid* fluid = m_fluid;
    u32 count = fluid->m_surface.m_sides.size();
    if (!count || !edges.size())
        return;
    s32 edge = 0;
    for (u32 i = 0; i < count; ++i, ++edge)
    {
        FluidSide& side = fluid->m_surface.m_sides[i];
        for (; edge < side.m_outline.m_index; ++edge)
            m_unk208.Add(edges[edge].m_position, -1);
        side.m_outline.m_first = m_unk208.GetSize();
        side.AddPoints(m_unk208, 2, 0);
        side.m_outline.m_last = m_unk208.GetSize() - 1;
    }
    if (edge < s32(edges.size()))
    {
        for (; edge < s32(edges.size()); ++edge)
            m_unk208.Add(edges[edge].m_position, -1);
        if (!m_points.IsLoop())
        {
            m_unk208.Add(AddPairs(edges[edges.size() - 1].m_position, edges[edges.size() - 1].m_vector), -1);
        }
    }
    m_unk208.Add(m_unk208.GetPosition(0), -1);
    m_unk208.SetLoop(1);
}

// After it was loaded
void Frise::Unk286A10()
{
    FriseConfig* config = GetConfig();
    const Material& material = config->m_textures[FindTexture(config)].m_material;
    FluidSurface& surface = m_fluid->m_surface;
    surface.SetFrise(this);
    u32 count = surface.m_sides.size();
    for (u32 i = 0; i < count; ++i)
    {
        FluidSide& side = surface.m_sides[i];
        side.m_material = material;
        if (m_shader)
            side.m_material.SetShader(m_shader);
    }
    u32 layerCount = surface.m_layers.size();
    for (u32 i = 0; i < layerCount; ++i)
        surface.m_layers[i].m_side = &surface.m_sides[surface.m_layers[i].m_index];
}

}  // namespace engine

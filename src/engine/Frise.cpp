#pragma inline_depth(7)
#pragma inline_max_size(450)
#include "Frise.h"
#include "MaterialShaderList.h"

#include "Actor.h"
#include "Engine.h"
#include "FriseConfig.h"
#include "GameMaterial.h"
#include "GameEvent.h"
#include "GfxAdapter.h"
#include "ObjectStates.h"
#include "PhysShape.h"
#include "ResourceManager.h"
#include "Serializer.h"
#include "World.h"

#include <float.h>

namespace engine {

void FriseIndices::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseIndices::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeNumbers(serializer, m_indices);
    serializer.SerializeU32(NULL, m_material);
}

void FriseGeometry::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseGeometry::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_movingIndices, flags);
    SerializeVector(serializer, m_movingVertices, flags);
    SerializeVector(serializer, m_stillIndices, flags);
    SerializeVector(serializer, m_stillVertices, flags);
    SerializeMember(serializer, m_overlayIndices, flags);
    SerializeVector(serializer, m_overlayVertices, flags);
}

void FriseCollision::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseCollision::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_points, flags);
    SerializePointers(serializer, m_lines, flags);
}

void FriseStillMesh::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseStillMesh::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_bounds, flags);
    SerializeMember(serializer, m_localBounds, flags);
}

void FriseMovingMesh::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseMovingMesh::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_bounds, flags);
    SerializeMember(serializer, m_localBounds, flags);
}

void FriseOverlayMesh::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseOverlayMesh::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_bounds, flags);
    SerializeMember(serializer, m_localBounds, flags);
    serializer.SerializeF32(NULL, m_unkA8);
    serializer.SerializeF32(NULL, m_unkAC);
}

void FriseFluid::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void FriseFluid::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_surface, flags);
    SerializeMember(serializer, m_bounds, flags);
    SerializeMember(serializer, m_localBounds, flags);
}

void Frise::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Frise::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Pickable::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, 0xC))
        serializer.SerializeColor(NULL, m_unk294);
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        SerializeOptional(serializer, m_collision, flags);
        SerializeOptional(serializer, m_stillMesh, flags);
        SerializeOptional(serializer, m_movingMesh, flags);
        SerializeOptional(serializer, m_overlayMesh, flags);
        SerializeMember(serializer, m_line, flags);
        SerializeMember(serializer, m_unk208, flags);
        SerializeMember(serializer, m_geometry, flags);
        SerializeOptional(serializer, m_fluid, flags);
        serializer.SerializeF32(NULL, m_unk188);
        serializer.SerializeF32(NULL, m_unk18C);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        SerializeVector(serializer, m_points.GetPoints(), flags);
        serializer.SerializeS32(NULL, m_points.GetLoop());
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0xF0) && !(flags & 0x1800))
        SerializeMember(serializer, m_points, flags);
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_UnkC0))
    {
        serializer.SerializePath(NULL, m_templatePath);
        serializer.SerializeU32(NULL, m_unkBC);
        serializer.SerializeS32(NULL, m_unk144);
        serializer.SerializeS32(NULL, m_unk148);
        serializer.SerializeVec2(NULL, m_unk124);
        serializer.SerializeS32(NULL, m_unk168);
        SerializeMember(serializer, m_unk16C, flags);
        serializer.SerializeF32(NULL, m_unk184);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0xC3))
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
            serializer.SerializeColor(NULL, m_parameters.m_color);
        serializer.EndCondition();
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0xC3))
    {
        SerializeMember(serializer, m_parameters, flags);
        serializer.SerializeF32(NULL, m_unk10C);
        serializer.SerializeF32(NULL, m_unk110);
        serializer.Unk60(NULL, m_unk114);
        serializer.Unk60(NULL, m_unk115);
        serializer.SerializeF32(NULL, m_unk118);
        serializer.SerializeVec2(NULL, m_unk11C);
        serializer.SerializeF32(NULL, m_unk12C);
        serializer.SerializeU32(NULL, m_unk130);
        serializer.SerializeU32(NULL, m_unk134);
        serializer.SerializeF32(NULL, m_unk138);
        serializer.SerializeS32(NULL, m_unk13C);
        serializer.SerializeS32(NULL, m_unkC0);
        serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_mode));
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk4, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk0, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk1, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk2, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk3, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Mode_Unk5, NULL);
        serializer.EndEnum();
        serializer.SerializePath(NULL, m_unk14C);
    }
    serializer.EndCondition();
}

Frise::Frise()
    : m_unkA0(0.0f), m_unkBC(0), m_unkC0(1), m_unk10C(0.0f), m_unk110(0.0f), m_unk114(0), m_unk115(0), m_unk118(1.0f), m_unk11C(Vec2::c_zero),
      m_unk124(Vec2::c_zero), m_unk130(0), m_unk134(0), m_unk138(1.0f), m_unk13C(0), m_mode(Mode_Unk4), m_unk144(0), m_unk148(0), m_shader(NULL), m_unk168(0),
      m_unk184(0.0f), m_unk188(0.0f), m_unk18C(0.0f), m_builder(0), m_unk194(0), m_unk198(0), m_unk19C_0(1), m_unk19C_1(0), m_unk19C_2(0), m_isLineAdded(0),
      m_unk1A4(0.0f), m_fluid(NULL), m_overlayMesh(NULL), m_movingMesh(NULL), m_stillMesh(NULL), m_collision(NULL), m_unk284(0.0f, 0.0f, 0.0f, 0.0f),
      m_unk294(0.0f, 0.0f, 0.0f, 0.0f), m_unk2A4(1.0f), m_unk2A8(1.0f), m_unk2AC(0), m_unk2B0(0)
{
    m_templatePath = Path::c_empty;
    m_unk1A4 = 0.0f;
    Unk293E74();
    m_line.SetOwner(this);
    m_unk16C.m_axes.m_xAxis.m_x = 1.0f;
    m_unk16C.m_axes.m_xAxis.m_y = 0.0f;
    m_unk16C.m_axes.m_yAxis.m_x = 0.0f;
    m_unk16C.m_axes.m_yAxis.m_y = 1.0f;
    m_unk16C.m_position.m_x = 0.0f;
    m_unk16C.m_position.m_y = 0.0f;
}

void Frise::Unk26CF04()
{
    m_geometry.Clear();
    Unk290CC0();
    Unk294A5C();
    DestroyCollision();
    Unk26E194();
    DestroyFluid();
    Unk293FD4();
}

void Frise::Unload(bbool unk)
{
    Unk26CF04();
    UnloadShader();
    Pickable::Unload(unk);
}

void Frise::Stop(bbool unk)
{
    if (m_collision)
    {
        for (u32 i = 0, count = m_collision->m_lines.size(); i < count; ++i)
        {
            if (PolyLine* line = m_collision->m_lines[i])
                line->RemoveHandle();
        }
    }
    Pickable::Stop(unk);
}

void Frise::Remove()
{
    if (!m_isRemoving)
    {
        Pickable::Remove();
        m_unk19C_0 = 0;
    }
}

void Frise::LoadTemplate()
{
    m_template = reinterpret_cast<ActorTemplate*>(g_engine.m_resources->GetTemplate<FriseConfig>(m_templatePath, GetHandle()));
}

void Frise::Load(u32 mode)
{
    Pickable::Load(mode);
    m_unk19C_1 = 0;
    m_unk2A4 = 1.0f;
    ResetParameters();
    ResetColors();
    LoadShader();
    SetUpdateMode(0);
    if (s32(mode) != 2)
    {
        if (m_unk168)
        {
            FinishBuild();
            CheckTransform();
        }
        else
            Unk26FBA0(0);
    }
    if (m_fluid)
        m_fluid->m_surface.ResetHeights();
    else if (!m_overlayMesh && !m_movingMesh)
    {
        m_unk194 = 1;
        m_unk198 = 1;
    }
}

void Frise::CheckTransform()
{
    if (Abs(m_unk184 - GetDepth()) > 0.00001f)
    {
        OnDepthChanged(m_unk184);
        UpdateShape();
        return;
    }
    Vec2Triple transform(GetPosition2(), m_angle, m_scale, m_flip);
    if (IsNearlyEqual(m_unk16C.m_position, transform.m_position, 0.00001f))
    {
        Vec2 last = m_unk16C.m_axes.GetScale();
        Vec2 scale = transform.m_axes.GetScale();
        if (IsNearlyEqual(scale, last, 0.00001f))
        {
            f32 angle = transform.m_axes.GetAngle();
            if (!(Abs(GetAngleDifference(angle, m_unk16C.m_axes.GetAngle())) > 0.00001f))
                return;
        }
    }
    UpdateShape();
}

// Keeps where the lines are before they move
inline void Frise::UpdateLastCollision()
{
    if (!m_unk13C)
        return;
    u32 count = m_collision ? m_collision->m_lines.size() : 0;
    for (u32 i = 0; i < count; ++i)
    {
        if (PhysShapePolyline* shape = m_collision->m_lines[i]->GetShape())
            static_cast<PhysShapeMovingPolyline*>(shape)->Update();
    }
}

inline void Frise::UpdateCollision()
{
    if (!m_unk13C)
        return;
    u32 count = m_collision ? m_collision->m_lines.size() : 0;
    for (u32 i = 0; i < count; ++i)
    {
        PolyLine* line = m_collision->m_lines[i];
        if (PhysShapePolyline* shape = line->GetShape())
        {
            static_cast<PhysShapeMovingPolyline*>(shape)->SetMoved();
            line->GetCollider()->UpdateBounds();
        }
    }
}

void Frise::UpdateShape()
{
    if (m_cell)
        m_unk198 = 1;
    UpdateLastCollision();
    MoveParts();
    ConnectLines();
    UpdateCollision();
}

inline void SetVec4(Vec4& to, f32 x, f32 y, f32 z, f32 w)
{
    to.m_x = x;
    to.m_y = y;
    to.m_z = z;
    to.m_w = w;
}

void Frise::Update(f32 time)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    if (!m_unk194 || m_unk198)
    {
        m_unkA0 += time;
        m_unk198 = 0;
        if (m_unk19C_0)
            Build(0);
        UpdateColor(time);
        UpdateLastCollision();
        if ((config->m_kind == FriseConfig::Kind_Fluid || config->m_kind == FriseConfig::Kind_Unk7) && m_fluid)
        {
            switch (config->m_kind)
            {
            case FriseConfig::Kind_Fluid:
                m_fluid->m_surface.UpdateSimple(time);
                break;
            case FriseConfig::Kind_Unk7:
                m_fluid->m_surface.Update(time);
                break;
            }
        }
    }
    if (m_stillMesh)
        return;
    if (m_movingMesh || m_overlayMesh)
    {
        m_unk1A4 += config->m_wave.m_unk4.m_radians;
        if (m_unk1A4 < 0.0f)
            m_unk1A4 = 6.2831855f + Modulo(m_unk1A4, 6.2831855f);
        else if (m_unk1A4 >= 6.2831855f)
            m_unk1A4 = Modulo(m_unk1A4, 6.2831855f);
        if (m_movingMesh)
        {
            Mesh& mesh = m_movingMesh->m_mesh;
            Material& material = mesh.GetMaterial(mesh.GetPart(0).m_unk0);
            Vec4 unk;
            SetVec4(unk, m_unkA0, m_unk12C, config->m_wave.m_unk0, m_unk1A4);
            MaterialParameters& parameters = material.GetParameters();
            parameters.m_values.m_vectors[0].m_x = unk.m_x;
            parameters.m_values.m_vectors[0].m_y = unk.m_y;
            parameters.m_values.m_vectors[0].m_z = unk.m_z;
            parameters.m_values.m_vectors[0].m_w = unk.m_w;
        }
        else
            Unk294890(config->m_wave);
    }
    if (m_fluid)
        m_fluid->m_surface.AttachObject();
}

void Frise::UpdateColor(f32 time)
{
    if (m_unk2A4 < 1.0f)
    {
        m_unk198 = 1;
        m_unk2A4 += time * m_unk2A8;
        m_drawnParameters.m_color = Mix(m_unk284, m_unk294, m_unk2A4);
        if (m_unk2A4 >= 1.0f)
        {
            if (m_unk2AC)
                Pause();
            else if (m_unk2B0)
                Remove();
        }
    }
}

void Frise::OnEvent(GameEvent* event)
{
    u32 i = 0;
    if (m_unk2B4.size())
    {
        for (; i < m_unk2B4.size(); ++i)
        {
            if (Actor* actor = GetObjectAs<Actor>(m_unk2B4[i]))
                actor->Send(event);
        }
    }

    if (EventDisableCollision* disable = DynamicCast<EventDisableCollision>(event, EventDisableCollision::c_id))
    {
        m_unk198 = 1;
        if (disable->IsDisabled())
        {
            m_unk19C_1 = 1;
            DisableCollision();
        }
        else
        {
            m_unk19C_1 = 0;
            if (m_unk8_8)
                EnableCollision();
        }
        return;
    }
    if (EventPause* pause = DynamicCast<EventPause>(event, EventPause::c_id))
    {
        m_unk198 = 1;
        if (pause->IsPaused())
            Pause();
        else
            Resume();
    }
    else if (EventShow* show = DynamicCast<EventShow>(event, EventShow::c_id))
    {
        m_unk198 = 1;
        m_unk2A4 = 0.0f;
        m_unk284 = m_drawnParameters.m_color;
        m_unk2AC = show->IsDisabledAfter();
        m_unk2B0 = show->IsRemovedAfter();
        if (show->HasColor())
            m_unk294 = show->GetColor();
        else
            m_unk294 = m_drawnParameters.m_color;
        if (show->HasAlpha())
        {
            f32 alpha = show->GetAlpha();
            f32 full = m_parameters.m_color.m_a;
            m_unk294.m_a = full * alpha;
        }
        if (show->GetDuration() > 0.0f)
            m_unk2A8 = 1.0f / show->GetDuration();
        else
            m_unk2A8 = FLT_MAX;
    }
    else if (EventTeleport* teleport = DynamicCast<EventTeleport>(event, EventTeleport::c_id))
    {
        if (teleport->HasTransform())
        {
            MoveTo(teleport->GetPosition());
            TurnTo(teleport->GetAngle());
        }
    }

    if (GetConfig() && (GetConfig()->m_kind == FriseConfig::Kind_Fluid || GetConfig()->m_kind == FriseConfig::Kind_Unk7) && m_fluid)
    {
        if (EventMoveFluid* move = DynamicCast<EventMoveFluid>(event, EventMoveFluid::c_id))
        {
            if (move->IsStart())
            {
                if (Actor* actor = static_cast<Actor*>(move->GetObject().Get()))
                    m_fluid->m_surface.AddMover(move->GetObject(), Vec2::c_zero, actor->GetRadius(), 1.0f, move->GetUnk1C(), 0, 0);
            }
            else
                m_fluid->m_surface.RemoveMover(move->GetObject(), Vec2::c_zero, 0);
        }
        else if (EventPushFluid* push = DynamicCast<EventPushFluid>(event, EventPushFluid::c_id))
        {
            if (push->IsStart())
                m_fluid->m_surface.AddMover(push->GetObject(), push->GetPosition(), push->GetUnk20(), push->GetUnk24(), push->GetUnk28(), push->GetUnk2C(), push->GetUnk30());
            else
                m_fluid->m_surface.RemoveMover(push->GetObject(), push->GetPosition(), push->GetUnk30());
        }
        else if (EventHitFluid* hit = DynamicCast<EventHitFluid>(event, EventHitFluid::c_id))
            m_fluid->m_surface.Hit(hit->GetPosition(), hit->GetUnk20(), hit->GetUnk18(), hit->GetUnk1C(), 1.0f);
        else if (EventEnterFluid* enter = DynamicCast<EventEnterFluid>(event, EventEnterFluid::c_id))
        {
            if (enter->IsEntering())
                m_fluid->m_surface.AddObject(enter->GetObject());
            else
                m_fluid->m_surface.RemoveObject(enter->GetObject());
        }
    }
}

void Frise::Unk26E194()
{
    m_line.Clear();
    m_unk208.Clear();
}

void Frise::Draw(void* unk) { DrawParts(unk); }

void Frise::SetColor(const Color& color) { m_drawnParameters.m_color = color; }

void Frise::SetAlpha(f32 alpha) { m_drawnParameters.m_color.m_a = alpha; }

void Frise::ResetColors()
{
    m_unk284 = m_parameters.m_color;
    m_unk294 = m_parameters.m_color;
}

void Frise::ResetParameters()
{
    m_drawnParameters.m_color = m_parameters.m_color;
    m_drawnParameters.m_unk10 = m_parameters.m_unk10;
    m_drawnParameters.m_area = GetFlatBounds();
}

void Frise::DrawParts(void* views)
{
    if (m_isRemoving)
        return;
    if (m_stillMesh)
    {
        m_stillMesh->m_mesh.SetParameters(m_drawnParameters);
        GetGfx()->m_worlds.AddMesh(views, &m_stillMesh->m_mesh, GetDepth(), GetHandle(), m_scene->GetRenderWorld());
    }
    if (m_movingMesh)
    {
        m_movingMesh->m_mesh.SetParameters(m_drawnParameters);
        GetGfx()->m_worlds.AddMesh(views, &m_movingMesh->m_mesh, 0.0001f + GetDepth(), GetHandle(), m_scene->GetRenderWorld());
    }
    if (m_overlayMesh)
    {
        m_overlayMesh->m_mesh.SetParameters(m_drawnParameters);
        GetGfx()->m_worlds.AddMesh(views, &m_overlayMesh->m_mesh, GetDepth(), GetHandle(), m_scene->GetRenderWorld());
    }
    if (m_fluid)
    {
        FluidSurface& surface = m_fluid->m_surface;
        Vector<FluidLayer>& layers = surface.m_layers;
        f32 lowest = m_position.m_z;
        f32 highest = m_position.m_z;
        u32 count = layers.size();
        for (u32 i = 0; i < count; ++i)
        {
            FluidLayer& layer = layers[i];
            f32 depth;
            if (!layer.m_config.m_unk8)
            {
                FluidSide* side = layer.m_side;
                Vec3 offset = layer.m_config.m_depth * side->m_unk248;
                depth = side->m_depth + offset.m_z;
            }
            else
                depth = layer.m_side->m_depth + layer.m_config.m_unk1C + layer.m_side->m_height * (layer.m_config.m_depth * layer.m_config.m_unk10);
            if (lowest > depth)
                lowest = depth;
            if (highest < depth)
                highest = depth;
        }
        Vector<FluidPrimitive>& primitives = m_fluid->m_surface.m_primitives;
        primitives.clear();
        for (u32 i = 0; i < count; ++i)
        {
            FluidLayer& layer = layers[i];
            Vector<View*>& list = *static_cast<Vector<View*>*>(views);
            bbool isVisible = 0;
            for (Vector<View*>::Iterator j = list.begin(); j != list.end(); ++j)
            {
                const Frustum& frustum = (*j)->GetCamera()->GetFrustum();
                if (frustum.IsVisible(layer.m_side->m_bounds, lowest) || frustum.IsVisible(layer.m_side->m_bounds, highest))
                {
                    isVisible = 1;
                    break;
                }
            }
            if (!isVisible)
                continue;
            s32 texture = layer.m_config.m_unk8;
            f32 depth;
            if (!texture)
            {
                FluidSide* side = layer.m_side;
                Vec3 offset = layer.m_config.m_depth * side->m_unk248;
                depth = side->m_depth + offset.m_z;
            }
            else
                depth = layer.m_side->m_depth + layer.m_config.m_depth;
            FluidPrimitive* primitive = NULL;
            Vector<FluidPrimitive>::Iterator end = primitives.end();
            for (Vector<FluidPrimitive>::Iterator j = primitives.begin(); j != end; ++j)
            {
                if (texture == j->m_texture && AbsSingle(depth - j->m_depth) < 1e-5f)
                    primitive = &*j;
            }
            if (!primitive)
            {
                FluidPrimitive& added = primitives.push_new();
                added.m_texture = texture;
                added.m_depth = depth;
                added.SetParameters(m_drawnParameters);
                added.m_bounds = layer.m_side->m_bounds;
                added.SetMaterial(layer.m_side->m_material);
                added.SetBlendMode(2);
                primitive = &primitives.back();
            }
            else
                primitive->m_bounds.Add(layer.m_side->m_bounds);
            FluidPatch& patch = primitive->m_patches.push_new();
            layer.m_side->MakePatch(layer.m_config, layer.m_parts, layer.m_transform, patch, layer.m_scale);
            patch.m_material = &layer.m_side->m_material;
        }
        for (Vector<FluidPrimitive>::Iterator i = primitives.begin(); i != primitives.end(); ++i)
            GetGfx()->m_worlds.AddMesh(views, &*i, i->m_depth, GetHandle(), m_scene->GetRenderWorld());
    }
}

void Frise::OnDepthChanged(f32 from)
{
    Vector<PolyLine*>* lines = m_collision ? &m_collision->m_lines : NULL;
    FriseConfig* config = GetConfig();
    if (lines)
    {
        DisableCollision();
        u32 count = lines->size();
        for (u32 i = 0; i < count; ++i)
        {
            PolyLine* line = (*lines)[i];
            line->SetDepth(m_position.m_z);
            line->GetConnection().Clear();
        }
        if (m_unk8_8 && !m_unk19C_1)
            EnableCollision();
    }
    m_line.SetDepth(m_position.m_z);
    RemoveLine();
    if (m_unk8_8 && config && config->m_unk78.IsValid())
        AddLine(config);
    UpdateShape();
}

void Frise::Unk84()
{
    if (GetConfig() && !GetConfig()->m_unkD4)
        Unk26FBA0(0);
    else
        UpdateShape();
}

void Frise::Start(bbool unk)
{
    Pickable::Start(unk);
    FriseConfig* config = GetConfig();
    if (!m_unkC0)
        m_unkC0 = m_parameters == PrimitiveParameters::c_default;
    if (config)
    {
        ResourceSet* resources = GetResources();
        if (m_unkC0 && !(config->m_parameters == PrimitiveParameters::c_default))
            m_parameters = config->m_parameters;
        if (config->m_unkC4)
            resources->AddChild(config->m_unkC4->GetResourceSet());
        if (config->m_unkC8)
            resources->AddChild(config->m_unkC8->GetResourceSet());
        if (config->m_unkCC)
            resources->AddChild(config->m_unkCC->GetResourceSet());
        u32 count = config->m_fluid.m_fluidParts.size();
        for (u32 i = 0; i < count; ++i)
        {
            FluidPartConfig& x = config->m_fluid.m_fluidParts[i];
            if (x.m_unk44)
                resources->AddChild(x.m_unk44->GetResourceSet());
            if (x.m_unk48)
                resources->AddChild(x.m_unk48->GetResourceSet());
        }
        u32 count2 = config->m_textures.size();
        for (u32 i = 0; i < count2; ++i)
        {
            if (config->m_textures[i].m_collisionObject)
                resources->AddChild(config->m_textures[i].m_collisionObject->GetResourceSet());
        }
    }
    if (m_fluid && config)
        m_fluid->m_surface.SpawnObject(config->m_fluid.m_objectPath);
}

void Frise::Unk26F6E0()
{
    Unk3182B0();
    ResetParameters();
}

void Frise::Reload()
{
    ObjectStates::SingleState* state = g_engine.m_states->FindSingle(this);
    if (state && state->m_saved)
    {
        state->m_saved->StartReading();
        BinarySerializer serializer;
        serializer.Init(state->m_saved, 0, NULL);
        Serialize(serializer, 0x4);
        m_drawnParameters.m_color = m_unk294;
        m_unk284 = m_unk294;
    }
}

void Frise::LoadShader()
{
    UnloadShader();
    if (!m_unk14C.IsDefault())
        m_shader = MaterialShaderList::GetInstance().Load(m_unk14C);
}

void Frise::UnloadShader()
{
    if (m_shader)
    {
        MaterialShaderList::GetInstance().Unload(m_shader);
        m_shader = NULL;
    }
}

void Frise::EnableCollision()
{
    if (!m_unk19C_2)
    {
        m_unk19C_2 = 1;
        if (m_collision)
        {
            for (u32 i = 0, count = m_collision->m_lines.size(); i < count; ++i)
                f32 depth = m_position.m_z;
            ConnectLines();
        }
    }
}

void Frise::DisableCollision()
{
    if (m_unk19C_2)
        m_unk19C_2 = 0;
}

void Frise::Unk60()
{
    Pickable::Unk60();
    if (!m_unk19C_1)
        EnableCollision();
    FriseConfig* config = GetConfig();
    if (config && config->m_unk78.IsValid())
        AddLine(config);
}

void Frise::Unk64()
{
    Pickable::Unk64();
    DisableCollision();
    RemoveLine();
}

void Frise::Unk26FBA0(bbool unk)
{
    m_unk19C_0 = 1;
    Build(unk);
}

void Frise::MoveParts()
{
    Vec2Triple transform(GetPosition2(), m_angle, m_scale, m_flip);
    MoveMeshes(transform);
    MoveCollision(transform);
    MoveLine(transform);
    UpdateFluid(transform);
    UpdateBounds(transform);
}

void Frise::UpdateFluid(const Vec2Triple& transform)
{
    FriseFluid* fluid = m_fluid;
    if (!fluid)
        return;
    u32 count = fluid->m_surface.m_layers.size();
    for (u32 i = 0; i < count; ++i)
    {
        FluidLayer& layer = fluid->m_surface.m_layers[i];
        layer.m_transform = transform;
        layer.m_scale = m_scale.m_y;
        FluidSide* side = layer.m_side;
        Vec2 a = transform.Transform(side->m_corners[0]);
        Vec2 b = transform.Transform(side->m_corners[2]);
        Vec2 top = transform.Transform(side->m_corners[1]);
        Vec2 direction = b - a;
        side->m_length = Sqrt(GetSquaredLength(direction));
        side->m_angle = atan2(direction.m_y, direction.m_x);
        if (side->m_length != 0.0f)
        {
            f32 scale = 1.0f / side->m_length;
            side->m_height = Dot(top - a, GetNormal(direction) * scale);
        }
        else
            side->m_height = 0.0f;
        MoveBounds(side->m_localBounds, side->m_bounds, transform);
    }
    MoveBounds(m_fluid->m_localBounds, m_fluid->m_bounds, transform);
}

void Frise::GetTransform(Matrix44& transform)
{
    transform.SetRotationZ(m_angle);
    transform.SetPosition(m_position);
    Vec3 scale(m_scale.m_x, m_scale.m_y, 0.5f * (m_scale.m_x + m_scale.m_y));
    if (m_flip)
        scale.m_x = m_scale.m_x * -1.0f;
    transform.Scale(scale);
}

void Frise::MoveCollision(const Vec2Triple& transform)
{
    if (!m_collision)
        return;
    u32 count = m_collision->m_lines.size();
    for (u32 i = 0; i < count; ++i)
    {
        PolyLine* line = m_collision->m_lines[i];
        const PointList& points = m_collision->m_points[i];
        line->GetConnection().Clear();
        u32 size = line->GetPoints().GetSize();
        if (m_flip)
        {
            u32 last = size - 1;
            for (u32 j = 0; j < size; ++j)
                line->SetPosition(transform.Transform(points.GetPosition(last - j)), j);
        }
        else
        {
            for (u32 j = 0; j < size; ++j)
                line->SetPosition(transform.Transform(points.GetPosition(j)), j);
        }
        line->SetChanged();
        line->Update();
        if (line->GetCollider())
        {
            line->GetCollider()->SetChanged();
            line->GetCollider()->UpdateBounds();
        }
    }
}

static inline Vec2 LowOf(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm
    {
        ps_sub result, a, b
        ps_sel result, result, b, a
    }
    return result;
}
static inline Vec2 HighOf(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm
    {
        ps_sub result, a, b
        ps_sel result, result, a, b
    }
    return result;
}

void Frise::MoveBounds(const Aabb& local, Aabb& bounds, const Vec2Triple& transform) const
{
    Vec2 a = transform.Transform(local.GetMin());
    Vec2 c = transform.Transform(local.GetMax());
    Vec2 b = transform.Transform(Merge(local.GetMin(), local.GetMax()));
    Vec2 low = LowOf(b, a), high = HighOf(b, a);
    low = LowOf(c, low);
    high = HighOf(c, high);
    Vec2 d = transform.Transform(Merge(local.GetMax(), local.GetMin()));
    bounds.SetMin(LowOf(d, low));
    bounds.SetMax(HighOf(d, high));
}

void Frise::MoveLine(const Vec2Triple& transform)
{
    u32 size = m_unk208.GetSize();
    if (!size)
        return;
    if (m_flip)
    {
        for (u32 i = 0; i < size; ++i)
            m_line.SetPosition(transform.Transform(m_unk208.GetPosition(size - 1 - i)), i);
    }
    else
    {
        for (u32 i = 0; i < size; ++i)
            m_line.SetPosition(transform.Transform(m_unk208.GetPosition(i)), i);
    }
    m_line.SetChanged();
    m_line.Update();
}

void Frise::UpdateColliders()
{
    if (m_collision)
    {
    u32 count = m_collision->m_lines.size();
    for (u32 i = 0; i < count; ++i)
    {
        PolyLine* line = m_collision->m_lines[i];
        if (m_unk13C)
        {
            if (PhysShapePolyline* shape = line->GetShape())
            {
                static_cast<PhysShapeMovingPolyline*>(shape)->SetMoved();
                static_cast<PhysShapeMovingPolyline*>(shape)->Update();
            }
        }
        if (line->GetCollider())
            line->GetCollider()->UpdateBounds();
    }
    }
}

void Frise::AddLine(FriseConfig* config)
{
    if (!m_isLineAdded)
    {
        g_engine.m_unk94->Add(m_line.GetHandle(), config->m_unk78, m_position.m_z);
        m_isLineAdded = 1;
    }
}

void Frise::RemoveLine()
{
    if (m_isLineAdded)
    {
        g_engine.m_unk94->Remove(m_line.GetHandle());
        m_isLineAdded = 0;
    }
}

void Frise::Pause()
{
    m_enabled = 0;
    DisableCollision();
    RemoveLine();
}

void Frise::Resume()
{
    m_enabled = 1;
    if (m_unk8_8)
    {
        if (!m_unk19C_1)
            EnableCollision();
        FriseConfig* config = GetConfig();
        if (config && config->m_unk78.IsValid())
            AddLine(config);
    }
}

#pragma inline_depth(8)
#pragma inline_max_size(600)
inline void Frise::OnMoved(const Vec3& from) { UpdateShape(); }

#pragma inline_depth(7)
#pragma inline_max_size(450)

}  // namespace engine

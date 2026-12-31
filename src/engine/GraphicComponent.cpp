#include "GraphicComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Scene.h"
#include "Serializer.h"

namespace engine {

void GraphicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
            serializer.SerializeColor(NULL, m_parameters.m_color);
        serializer.EndCondition();
        SerializeMember(serializer, m_parameters, flags);
        serializer.SerializeU32(NULL, m_unk60);
        serializer.SerializeS32(NULL, m_unk38);
        serializer.SerializeS32(NULL, m_unk30);
        serializer.SerializeS32(NULL, m_unk34);
    }
    serializer.EndCondition();
}

GraphicComponent::GraphicComponent()
    : m_blendMode(2),
      m_unk14(2),
      m_alpha(1.0f),
      m_startAlpha(1.0f),
      m_endAlpha(1.0f),
      m_fadeDuration(1.0f),
      m_fadeTime(0.0f),
      m_disableAfterFade(0),
      m_removeAfterFade(0),
      m_shadowFollows(0),
      m_shadowHasNoOffset(0),
      m_hasShadow(0),
      m_alphaChanged(1),
      m_unk30(-1),
      m_unk34(-1),
      m_unk38(0),
      m_parameters(PrimitiveParameters()),
      m_unk60(0),
      m_shadow(NULL)
{
}

GraphicComponent::~GraphicComponent()
{
    delete m_shadow;
    m_shadow = NULL;
}

void GraphicComponent::Unload()
{
    if (m_shadow)
        DestroyShadowBuffers();
}

void GraphicComponent::Load(u32 mode)
{
    if (m_unk30 == -1 || GetTemplate()->m_unk184)
        m_unk30 = GetTemplate()->m_unk180;
    if (m_unk34 == 1 || !GetTemplate()->m_hasShadow)
        m_hasShadow = 0;
    else
        m_hasShadow = 1;
    if (GetTemplate()->m_unk13C)
    {
        m_blendMode = GetTemplate()->m_unk13C;
        m_unk14 = GetTemplate()->m_unk13C;
    }
    else
    {
        m_blendMode = GetTemplate()->m_blendMode;
        m_unk14 = GetTemplate()->m_unk144;
    }
    if (m_hasShadow)
    {
        m_shadow = new (MemoryId_Graphic) Shadow;
        m_shadow->m_isVisible = 0;
        m_shadow->m_alpha = 1.0f;
        m_shadow->m_scale = 1.0f;
        if (!m_shadow->m_mesh.GetVertexBuffer())
            CreateShadow();
    }
    m_actor->AddListener(EventShow::c_id, this);
    m_actor->AddListener(EventReset::c_id, this);
}

void GraphicComponent::Stop()
{
    if (m_shadow)
    {
        DestroyShadowBuffers();
        delete m_shadow;
        m_shadow = NULL;
    }
}

void GraphicComponent::OnReload()
{
    ResetAlpha();
}

void GraphicComponent::ResetAlpha()
{
    SetAlpha(1.0f);
    m_fadeDuration = 0.0f;
    m_fadeTime = 0.0f;
}

void GraphicComponent::UpdateFade(f32 time)
{
    if (m_fadeTime <= 0.0f || m_fadeDuration <= 0.0f)
        return;
    m_fadeTime -= time;
    if (m_fadeTime <= 0.0f)
    {
        SetAlpha(m_endAlpha);
        if (m_disableAfterFade)
            m_actor->Disable();
        else if (m_removeAfterFade)
            m_actor->Remove();
    }
    else
        SetAlpha((1.0f - m_fadeTime / m_fadeDuration) * (m_endAlpha - m_startAlpha) + m_startAlpha);
}

Vec2 GraphicComponent::GetOffset() const
{
    return GetTemplate()->GetOffset();
}

void GraphicComponent::UpdateShadow(f32 unk, f32 angle)
{
    if (m_hasShadow)
    {
        m_shadow->m_isVisible = 0;
        m_shadow->m_firstPoint = 1;
        m_shadow->m_lastPoint = 3;
        Vec2 offset = m_shadowHasNoOffset ? Vec2::c_zero : m_actor->GetScale() * reinterpret_cast<const Vec2&>(GetTemplate()->m_shadowOffset);
        if (GetTemplate()->m_turnShadow)
        {
            if (m_actor->IsFlipped())
                angle = 3.1415927f - angle;
            offset = Rotate(offset, angle);
        }
        if (m_actor->IsFlipped())
            offset.m_x *= -1.0f;
        if (m_shadowFollows)
            MoveShadow(offset);
        else
            FindGround(offset);
    }
}

void GraphicComponent::MoveShadow(const Vec2& offset)
{
    Vec2 position = GetOffset() + offset;
    Vec2 size = GetShadowSize();
    m_shadow->m_alpha = m_alpha;
    size.m_x *= m_shadow->m_scale;
    f32 width = m_shadow->m_alpha * size.m_x;
    width = 0.5f * width;
    Vec2 center = reinterpret_cast<const Vec2&>(m_actor->GetPosition()) + position;
    Vec2 right = Vec2::c_right * width;
    Vec2 start = center - right;
    Vec2 end = center + right;
    m_shadow->m_points[1] = Vec3(start.m_x, start.m_y, m_actor->GetDepth());
    m_shadow->m_points[2] = Vec3(center.m_x, center.m_y, m_actor->GetDepth());
    m_shadow->m_points[3] = Vec3(end.m_x, end.m_y, m_actor->GetDepth());
    m_shadow->m_isVisible = 1;
    BuildShadow();
}

// This version of the game can't look for the ground
void GraphicComponent::FindGround(const Vec2& offset)
{
    Vec2 ray;
    ContactList contacts;
    ray = Vec2(0.0f, -GetTemplate()->m_shadowDistance);
}

void GraphicComponent::Update(f32 time)
{
    UpdateFade(time);
}

void GraphicComponent::CreateShadow()
{
    DestroyShadowBuffers();
    Shadow* shadow = m_shadow;
    Mesh& mesh = shadow->m_mesh;
    Mesh::VertexFormat vertices;
    vertices.m_count = Shadow::c_vertexCount;
    vertices.m_format = 7;
    vertices.m_size = sizeof(MeshVertex);
    vertices.m_bufferCount = 2;
    vertices.m_unk10 = 6;
    Mesh::IndexFormat indices;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
    indices.m_count = Shadow::c_segmentCount * 6;
    MeshKey key;
    mesh.CreateBuffers(key, vertices, indices);
    if (mesh.GetPartCount() == 0)
    {
        mesh.AddPart(GetTemplate()->m_material);
        mesh.ClearFlag(Primitive::Flag_Unk1);
    }
    MeshPart& part = mesh.GetPart(0);
    u16* data;
    mesh.LockIndices(data);
    for (u32 i = 0; i < Shadow::c_segmentCount; ++i)
    {
        u32 first = i * 2;
        data[i * 6] = first;
        data[i * 6 + 1] = first + 1;
        data[i * 6 + 2] = first + 3;
        data[i * 6 + 3] = first + 3;
        data[i * 6 + 4] = first + 2;
        data[i * 6 + 5] = first;
    }
    mesh.UnlockIndices();
    part.m_count = Shadow::c_segmentCount * 6;
    Matrix44 transform = Matrix44::MakeIdentity();
    mesh.SetTransform(transform);
}

void GraphicComponent::DestroyShadowBuffers()
{
    m_shadow->m_mesh.DestroyBuffers(1);
}

void GraphicComponent::BuildShadow()
{
    Vec2 size = GetShadowSize();
    size.m_x *= m_shadow->m_scale;
    f32 height = 0.5f * (m_shadow->m_alpha * size.m_y);
    f32 position = 0.0f;
    u32 count = m_shadow->m_lastPoint - m_shadow->m_firstPoint;
    Vec3 direction;
    Vec3 normal;
    Vec3 lastNormal;
    for (u32 i = 0; i < count; ++i)
    {
        u32 vertex = i * 2;
        const Vec3& start = m_shadow->m_points[i + m_shadow->m_firstPoint];
        const Vec3& end = m_shadow->m_points[i + m_shadow->m_firstPoint + 1];
        Vec3 difference = end - start;
        f32 length = difference.GetLength();
        direction = difference.GetNormalized();
        normal.SetCross(Vec3::c_zAxis, direction);
        if (i != 0)
        {
            normal.m_x = Mix(normal.m_x, lastNormal.m_x, 0.5f);
            normal.m_y = Mix(normal.m_y, lastNormal.m_y, 0.5f);
            normal.Normalize();
        }
        lastNormal = normal;
        normal *= height;
        m_shadow->m_vertices[vertex].m_position = start - normal;
        m_shadow->m_vertices[vertex + 1].m_position = start + normal;
        m_shadow->m_vertices[vertex].m_texturePosition = Vec2(position, 0.0f);
        m_shadow->m_vertices[vertex + 1].m_texturePosition = Vec2(position, 1.0f);
        position += length / size.m_x;
        if (i == count - 1)
        {
            normal = Vec3(-direction.m_y, direction.m_x, direction.m_z);
            normal *= height;
            m_shadow->m_vertices[vertex + 2].m_position = end - normal;
            m_shadow->m_vertices[vertex + 3].m_position = end + normal;
            m_shadow->m_vertices[vertex + 2].m_texturePosition = Vec2(1.0f, 0.0f);
            m_shadow->m_vertices[vertex + 3].m_texturePosition = Vec2(1.0f, 1.0f);
        }
    }
    Color color = Color::White();
    color.m_a = GetTemplate()->m_shadowAlpha;
    color.m_a *= m_shadow->m_alpha;
    ColorInteger value(color);
    for (u32 i = 0; i < Shadow::c_vertexCount; ++i)
        m_shadow->m_vertices[i].m_color = value;
}

void GraphicComponent::DrawShadow(void* view)
{
    Shadow* shadow = m_shadow;
    if (shadow && shadow->m_isVisible)
    {
        Mesh* mesh = &shadow->m_mesh;
        mesh->UseNextVertexBuffer();
        VertexBuffer* buffer = mesh->GetVertexBuffer();
        u32 count = m_shadow->m_lastPoint - m_shadow->m_firstPoint;
        mesh->GetPart(0).m_first = 0;
        mesh->GetPart(0).m_count = count * 6;
        void* data = NULL;
        u32 vertexCount = count * 2 + 2;
        GetGfx()->m_buffers.Lock(buffer, data);
        if (data)
        {
            CopyMemory(data, m_shadow->m_vertices, vertexCount * sizeof(MeshVertex));
            GetGfx()->m_buffers.Unlock(buffer);
            GetGfx()->m_worlds.AddMesh(view, mesh, m_actor->GetDepth() - 0.01f + GetTemplate()->m_shadowOffset.m_z, m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
        }
    }
}

void GraphicComponent::ReceiveEvent(GameEvent* event)
{
    if (EventShow* show = DynamicCast<EventShow>(event, EventShow::c_id))
    {
        if (show->HasAlpha())
        {
            m_startAlpha = m_alpha;
            m_endAlpha = show->GetAlpha();
            m_fadeDuration = show->GetDuration();
            if (m_fadeDuration <= 0.0f)
                SetAlpha(m_endAlpha);
            else
                m_fadeTime = m_fadeDuration;
            m_disableAfterFade = show->IsDisabledAfter();
            m_removeAfterFade = show->IsRemovedAfter();
        }
    }
    else if (event->IsClass(EventReset::c_id))
        ResetAlpha();
}

Aabb GraphicComponent::GetBounds() const
{
    const GraphicComponent_Template* t = GetTemplate();
    if (!t || (t->GetBounds().GetMin() == Vec2::c_zero && t->GetBounds().GetMax() == Vec2::c_zero))
        return Aabb(reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMin()), reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMax()));
    Aabb bounds = t->GetBounds();
    bounds.Scale(m_actor->GetScale());
    bounds.Rotate(m_actor->GetAngle());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    return bounds;
}

Vec2 GraphicComponent::GetShadowSize() const
{
    return GetTemplate()->m_shadowSize * m_actor->GetScale();
}

void GraphicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

static inline void DescribeEnumValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void GraphicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_unk13C);
    serializer.SerializeU32(NULL, m_blendMode);
    serializer.SerializeU32(NULL, m_unk144);
    SerializeMember(serializer, m_bounds, flags);
    serializer.SerializeS32(NULL, m_unk158);
    serializer.SerializeVec2(NULL, m_offset);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angle));
    serializer.BeginEnum(NULL, m_unk168);
    DescribeEnumValue(serializer, 0);
    DescribeEnumValue(serializer, 1);
    DescribeEnumValue(serializer, 2);
    DescribeEnumValue(serializer, 3);
    DescribeEnumValue(serializer, 4);
    DescribeEnumValue(serializer, 5);
    DescribeEnumValue(serializer, 6);
    DescribeEnumValue(serializer, 7);
    DescribeEnumValue(serializer, 8);
    DescribeEnumValue(serializer, 9);
    DescribeEnumValue(serializer, 10);
    DescribeEnumValue(serializer, 11);
    DescribeEnumValue(serializer, 12);
    DescribeEnumValue(serializer, 13);
    DescribeEnumValue(serializer, 14);
    DescribeEnumValue(serializer, 15);
    DescribeEnumValue(serializer, 16);
    DescribeEnumValue(serializer, 17);
    DescribeEnumValue(serializer, 18);
    DescribeEnumValue(serializer, 19);
    DescribeEnumValue(serializer, 21);
    serializer.EndEnum();
    serializer.BeginEnum(NULL, m_unk16C);
    DescribeEnumValue(serializer, 0);
    DescribeEnumValue(serializer, 1);
    DescribeEnumValue(serializer, 2);
    DescribeEnumValue(serializer, 3);
    DescribeEnumValue(serializer, 4);
    DescribeEnumValue(serializer, 5);
    DescribeEnumValue(serializer, 6);
    DescribeEnumValue(serializer, 7);
    serializer.EndEnum();
    serializer.SerializeColor(NULL, m_unk170);
    serializer.SerializeS32(NULL, m_unk180);
    serializer.SerializeS32(NULL, m_unk184);
    serializer.SerializeS32(NULL, m_hasShadow);
    serializer.SerializeS32(NULL, m_turnShadow);
    serializer.SerializeVec2(NULL, m_shadowSize);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeF32(NULL, m_shadowAlpha);
    serializer.SerializeF32(NULL, m_shadowDistance);
    serializer.SerializeVec3(NULL, m_shadowOffset);
    serializer.SerializeF32(NULL, m_unk1AC);
}

GraphicComponent_Template::GraphicComponent_Template()
    : m_unk13C(0),
      m_blendMode(2),
      m_unk144(2),
      m_bounds(Aabb(Vec2::c_zero, Vec2::c_zero)),
      m_unk158(0),
      m_offset(Vec2::c_zero),
      m_angle(0.0f),
      m_unk168(2),
      m_unk16C(0),
      m_unk170(Color::Zero()),
      m_unk180(0),
      m_unk184(0),
      m_hasShadow(0),
      m_turnShadow(0),
      m_shadowSize(Vec2(1.8f, 0.3f)),
      m_shadowAlpha(1.0f),
      m_shadowDistance(4.0f),
      m_shadowOffset(Vec3::c_zero),
      m_unk1AC(0.0f)
{
}

bbool GraphicComponent_Template::Load(bbool unk)
{
    m_material.Load(m_actorTemplate->GetResourceSet());
    return 1;
}

void GraphicComponent_Template::Unload(bbool unk)
{
    m_material.Unload(m_actorTemplate->GetResourceSet());
}

}  // namespace engine

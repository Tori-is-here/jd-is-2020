#include "MaterialGraphicComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Matrix44.h"
#include "Scene.h"
#include "Serializer.h"
#include "SystemAdapter.h"
#include "Triangulate.h"

namespace engine {

static u32 s_waitingCount;
static u32 s_waitingTemplateCount;
static Vector<View*> s_visibleViews;

void MaterialGraphicComponent::Serialize(Serializer& serializer, u32 flags)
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

static inline void DescribeAnchors(Serializer& serializer)
{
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
    serializer.EndEnum();
}

void MaterialGraphicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
            serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
        serializer.EndCondition();
        u32 index = m_atlasIndex;
        serializer.Unk50("AtlasIndex", index, 0);
        m_atlasIndex |= u32(-1);
        m_atlasIndex = index;
        u32 anchor = m_anchor;
        serializer.UnkB0("anchor", anchor, 1);
        m_anchor |= u32(-1);
        m_anchor = anchor;
        DescribeAnchors(serializer);
        serializer.SerializeVec2(NULL, m_customAnchor);
        SerializeMember(serializer, m_material, flags);
        if ((flags & 1) && !(serializer.m_flags & Serializer::Flag_Unk4))
            RecreateShape();
        serializer.SerializeVec3(NULL, m_waveSize);
        serializer.SerializeF32(NULL, m_waveSpeed);
        serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angleX));
        serializer.Unk80(NULL, reinterpret_cast<u32&>(m_angleY));
        if (serializer.BeginCondition(flags, Serializer::Condition_UnkC0))
        {
            u32 anchor = m_oldAnchor;
            serializer.UnkB0("oldAnchor", anchor, 1);
            m_oldAnchor |= u32(-1);
            m_oldAnchor = anchor;
            DescribeAnchors(serializer);
        }
        serializer.EndCondition();
        if ((flags & 1) && !(serializer.m_flags & Serializer::Flag_Unk4))
            m_transformChanged = 1;
    }
    serializer.EndCondition();
}

MaterialGraphicComponent::MaterialGraphicComponent()
    : m_customAnchor(0.0f, 0.0f),
      m_atlasIndex(0),
      m_anchor(Anchor_Center),
      m_oldAnchor(Anchor_Center),
      m_isVisible(1),
      m_transformChanged(1),
      m_waveSize(0.0f, 0.0f, 0.0f),
      m_waveSpeed(1.0f),
      m_angleX(0.0f),
      m_angleY(0.0f),
      m_extraAngles(Vec2::c_zero),
      m_size(Vec2::c_zero),
      m_anchorOffset(0.0f, 0.0f, 0.0f),
      m_lastScale(0.0f, 0.0f, 0.0f),
      m_wave(NULL)
{
    ++s_waitingCount;
}

MaterialGraphicComponent::~MaterialGraphicComponent()
{
    --s_waitingCount;
    DestroyShape();
    delete m_wave;
    m_wave = NULL;
}

// Half of the size of what is around the points
static Vec2 GetHalfSize(const TextureAtlas::Shape& shape, u32 count)
{
    f32 left = shape[0].m_x, right = left;
    f32 bottom = shape[0].m_y, top = bottom;
    for (u32 i = 1; i < count; ++i)
    {
        if (shape[i].m_x < left)
            left = shape[i].m_x;
        if (shape[i].m_x > right)
            right = shape[i].m_x;
        if (shape[i].m_y < bottom)
            bottom = shape[i].m_y;
        if (shape[i].m_y > top)
            top = shape[i].m_y;
    }
    return Vec2((right - left) * 0.5f, (top - bottom) * 0.5f);
}

void MaterialGraphicComponent::CreateShape(const TextureAtlas* atlas)
{
    u32 count = atlas->GetCount();
    m_size.m_x = atlas->GetSize().m_x;
    m_size.m_y = atlas->GetSize().m_y;
    if (count)
    {
        u32 last = count - 1;
        m_atlasIndex = m_atlasIndex < last ? m_atlasIndex : last;
        const TextureAtlas::Shape* shape = atlas->GetShape(m_atlasIndex);
        const ShapeDetail* detail = atlas->GetDetail(m_atlasIndex);
        if (shape && shape->size())
        {
            u32 pointCount = shape->size();
            if (pointCount == 2)
                CreateLine(atlas, detail, shape);
            else if (detail && detail->m_triangles.size())
                CreateTriangles(atlas, detail, shape, pointCount);
            else
                CreatePolygon(atlas, detail, shape, pointCount);
        }
    }
}

static inline bbool IsNearlyZero(register f32 x, f32 tolerance = 0.00001f)
{
    register f32 length;
    asm { fabs length, x }
    return length <= tolerance;
}

inline bbool MaterialGraphicComponent::HasWave(const ShapeDetail* detail) const
{
    f32 speed = m_waveSpeed;
    bbool hasPoints = detail && detail->HasPoints();
    return hasPoints && detail->m_hasWave && !IsNearlyZero(speed);
}

inline Vec2 GetAverage(const Vec2* points, u32 count)
{
    Vec2 result(points[0]);
    for (u32 i = 1; i < count; ++i)
        result += points[i];
    result *= 1.0f / count;
    return result;
}

template <class T>
static void CopyIndices(const T& indices, Mesh& mesh)
{
    u16* data = NULL;
    mesh.LockIndices(data);
    CopyMemory(data, &indices[0], indices.size() * sizeof(u16));
    mesh.UnlockIndices();
}

template <class T>
static void CopyVertices(const T& vertices, Mesh& mesh)
{
    void* data = NULL;
    mesh.LockVertices(data);
    CopyMemory(data, &vertices[0], vertices.size() * sizeof(MeshVertex));
    mesh.UnlockVertices();
}

template <class S, class P, class V>
static void BuildVertices(const S& shape, const P& positions, const ShapeDetail* detail, V& vertices, Aabb& bounds)
{
    bounds.SetEmpty();
    bbool hasDetail = detail && detail->m_points.size();
    u32 count = shape.size();
    for (u32 i = 0; i < count; ++i)
    {
        MeshVertex vertex;
        vertex.m_position.m_x = positions[i].m_x;
        vertex.m_position.m_y = positions[i].m_y;
        vertex.m_position.m_z = 0.0f;
        if (hasDetail)
            reinterpret_cast<u32&>(vertex.m_color) = detail->m_points[i].m_color;
        else
            reinterpret_cast<u32&>(vertex.m_color) = 0xFFFFFFFF;
        vertex.m_texturePosition = shape[i];
        if (hasDetail)
        {
            const ShapeDetail::Point& point = detail->m_points[i];
            vertex.m_position.m_x += point.m_offset.m_x;
            vertex.m_position.m_y += point.m_offset.m_y;
            vertex.m_position.m_z += point.m_depth;
        }
        vertices.push_back(vertex);
        bounds.Add(reinterpret_cast<const Vec2&>(vertex.m_position));
    }
}

static inline void InitFormats(Mesh::VertexFormat& vertices, Mesh::IndexFormat& indices, u32 vertexCount, bbool hasWave)
{
    vertices.m_unk10 = 6;
    vertices.m_count = vertexCount;
    vertices.m_format = 7;
    vertices.m_size = sizeof(MeshVertex);
    vertices.m_bufferCount = hasWave != 0;
    indices.m_count = 0;
    indices.m_unk4 = 0;
    indices.m_unk8 = 0;
    indices.m_unkC = 0;
}

// Shapes with two points aren't drawn
void MaterialGraphicComponent::CreateLine(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape) {}

void MaterialGraphicComponent::CreatePolygon(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape, u32 count)
{
    bbool hasWave = HasWave(detail);
    Vec2 center = GetAverage(&(*shape)[0], count);
    Vector<Vec2> positions;
    positions.Reserve(count);
    for (u32 i = 0; i < count; ++i)
    {
        Vec2 position(((*shape)[i].m_x - center.m_x) * atlas->GetSize().m_x, (center.m_y - (*shape)[i].m_y) * atlas->GetSize().m_y);
        positions.push_back(position);
    }
    Vector<u16> indices;
    indices.resize(count * 4);
    u32 indexCount = Triangulate(&positions[0], count, &indices[0]) * 3;
    indices.resize(indexCount);
    if (indexCount > 2)
    {
        MeshKey key(atlas, m_atlasIndex, hasWave ? MeshKey::Type_None : MeshKey::Type_Shape);
        Mesh::VertexFormat vertexFormat;
        Mesh::IndexFormat indexFormat;
        InitFormats(vertexFormat, indexFormat, count, hasWave);
        indexFormat.m_count = indexCount;
        if (!m_mesh.CreateBuffers(key, vertexFormat, indexFormat))
        {
            CreateVertices(detail, *shape, positions, hasWave);
            CopyIndices(indices, m_mesh);
        }
        m_material.EnableWave(hasWave);
        m_material.SetWave(m_waveSize, m_waveSpeed);
        MeshPart& part = m_mesh.GetPart(m_mesh.AddPart(m_material));
        part.m_count = indexCount;
        part.m_first = 0;
    }
}

void MaterialGraphicComponent::CreateTriangles(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape, u32 count)
{
    bbool hasWave = HasWave(detail);
    MeshKey key(atlas, m_atlasIndex, hasWave ? MeshKey::Type_None : MeshKey::Type_Shape);
    Mesh::VertexFormat vertexFormat;
    Mesh::IndexFormat indexFormat;
    InitFormats(vertexFormat, indexFormat, count, hasWave);
    indexFormat.m_count = detail->m_triangles.size() * 3;
    if (!m_mesh.CreateBuffers(key, vertexFormat, indexFormat))
    {
        Vec2 center = GetHalfSize(*shape, count);
        Vector<Vec2> positions;
        positions.Reserve(count);
        for (u32 i = 0; i < count; ++i)
        {
            Vec2 position(((*shape)[i].m_x - center.m_x) * atlas->GetSize().m_x, (center.m_y - (*shape)[i].m_y) * atlas->GetSize().m_y);
            positions.push_back(position);
        }
        CreateVertices(detail, *shape, positions, hasWave);
        u32 triangleCount = detail->m_triangles.size();
        Vector<u16> indices;
        indices.Reserve(triangleCount * 3);
        for (u32 i = 0; i < triangleCount; ++i)
        {
            const ShapeDetail::Triangle& triangle = detail->m_triangles[i];
            indices.push_back(triangle.m_a);
            indices.push_back(triangle.m_b);
            indices.push_back(triangle.m_c);
        }
        u16* data = NULL;
        m_mesh.LockIndices(data);
        CopyMemory(data, &indices[0], indices.size() * sizeof(u16));
        m_mesh.UnlockIndices();
    }
    m_material.EnableWave(hasWave);
    m_material.SetWave(m_waveSize, m_waveSpeed);
    MeshPart& part = m_mesh.GetPart(m_mesh.AddPart(m_material));
    part.m_count = indexFormat.m_count;
    part.m_first = 0;
}

void MaterialGraphicComponent::CreateVertices(const ShapeDetail* detail, const TextureAtlas::Shape& shape, const Vector<Vec2>& positions, bbool hasWave)
{
    Aabb bounds;
    if (!hasWave)
    {
        Vector<MeshVertex> vertices;
        BuildVertices(shape, positions, detail, vertices, bounds);
        CopyVertices(vertices, m_mesh);
    }
    else
    {
        u32 count = shape.size();
        m_wave = new (MemoryId_Actor) Wave(count);
        BuildVertices(shape, positions, detail, m_wave->m_vertices, bounds);
        for (u32 i = 0; i < count; ++i)
        {
            m_wave->m_factors.push_back(detail->m_points[i].m_waveFactor);
            m_wave->m_phases.push_back(3.1415927f * detail->m_points[i].m_wavePhase);
            m_wave->m_positions.push_back(m_wave->m_vertices[i].m_position);
        }
        CopyVertices(m_wave->m_vertices, m_mesh);
    }
    m_mesh.SetBounds(bounds, 0.0f);
}

void MaterialGraphicComponent::DestroyShape() { m_mesh.DestroyBuffers(1); }

void MaterialGraphicComponent::CreateRectangle()
{
    Vec2 size(2.0f, 2.0f);
    m_size.m_x = 2.0f;
    m_size.m_y = 2.0f;
    MeshKey key(NULL, 0, MeshKey::Type_Rectangle);
    Mesh::VertexFormat vertexFormat;
    Mesh::IndexFormat indexFormat;
    InitFormats(vertexFormat, indexFormat, 4, 0);
    indexFormat.m_count = 6;
    if (!m_mesh.CreateBuffers(key, vertexFormat, indexFormat))
    {
        FixedVector<Vec2, 4> shape;
        shape.push_back(Vec2(0.0f, 0.0f));
        shape.push_back(Vec2(1.0f, 0.0f));
        shape.push_back(Vec2(1.0f, 1.0f));
        shape.push_back(Vec2(0.0f, 1.0f));
        FixedVector<Vec2, 4> positions;
        Vec2 center = GetAverage(&shape[0], shape.size());
        for (u32 i = 0; i < shape.size(); ++i)
        {
            Vec2 position((shape[i].m_x - center.m_x) * size.m_x, (center.m_y - shape[i].m_y) * size.m_y);
            positions.push_back(position);
        }
        Aabb bounds;
        FixedVector<MeshVertex, 4> vertices;
        BuildVertices(shape, positions, NULL, vertices, bounds);
        CopyVertices(vertices, m_mesh);
        FixedVector<u16, 16> indices;
        indices.resize(16);
        u32 count = Triangulate(&shape[0], shape.size(), &indices[0]) * 3;
        indices.resize(count);
        CopyIndices(indices, m_mesh);
    }
    m_material.SetWave(m_waveSize, m_waveSpeed);
    MeshPart& part = m_mesh.GetPart(m_mesh.AddPart(m_material));
    part.m_count = 6;
    part.m_first = 0;
}

void MaterialGraphicComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    CreateShape();
    if (mode == 3)
    {
        Vec2 offset = GetAnchorOffset(m_size, m_oldAnchor);
        m_anchorOffset = -Vec3(offset.m_x, offset.m_y, 0.0f);
    }
    else
    {
        Vec2 offset = GetAnchorOffset(m_size, m_anchor);
        m_anchorOffset = -Vec3(offset.m_x, offset.m_y, 0.0f);
        m_oldAnchor = m_anchor;
    }
    UpdateBounds();
    UpdateTransform();
    m_actor->AddListener(EventShow::c_id, this);
}

void MaterialGraphicComponent::Unload()
{
    m_material.Unload(m_actor->GetResources());
    m_mesh.DestroyBuffers(1);
    GraphicComponent::Unload();
}

void MaterialGraphicComponent::SetTexturePath(const Path& x)
{
    if (!(m_material.GetTexturePath(0).Get() == x))
    {
        if (m_actor && !m_material.GetTexturePath(0).Get().IsDefault())
            m_material.Unload(m_actor->GetResources());
        m_material.GetTexturePath(0).Set(x);
        if (m_actor && !m_material.GetTexturePath(0).Get().IsDefault())
            m_material.Load(m_actor->GetResources());
        SetMaterial(m_material);
    }
}

void MaterialGraphicComponent::ReceiveEvent(GameEvent* event) { GraphicComponent::ReceiveEvent(event); }

void MaterialGraphicComponent::SetMaterial(const Material& x)
{
    if (m_mesh.GetPartCount())
    {
        m_mesh.GetMaterial(0) = x;
        m_mesh.AddMaterial(x, m_mesh.GetParameters().m_unk10);
        m_mesh.GetMaterial(0).SetWaveSize(m_waveSize);
        m_mesh.GetMaterial(0).SetWaveSpeed(m_waveSpeed);
    }
}

void MaterialGraphicComponent::SetTexture(Texture* x) { m_mesh.GetMaterial(0).SetTexture(0, x); }

void MaterialGraphicComponent::Draw(void* views)
{
    if (m_isVisible && m_alpha > 1.0f / 255.0f)
    {
        if (m_unk38)
            GetGfx()->m_worlds.Unk2AFC4C(views, &m_mesh, m_actor->GetDepth(), ObjectReference::c_none, m_actor->GetScene()->GetRenderWorld());
        else
        {
            Vector<View*>& all = *static_cast<Vector<View*>*>(views);
            for (Vector<View*>::Iterator i = all.begin(); i != all.end(); ++i)
            {
                if (m_mesh.IsVisible(*i))
                    s_visibleViews.push_back(*i);
            }
            GetGfx()->m_worlds.AddMesh(&s_visibleViews, &m_mesh, m_actor->GetDepth(), m_actor->GetHandle(), m_actor->GetScene()->GetRenderWorld());
            s_visibleViews.clear();
        }
    }
}

void MaterialGraphicComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    if (m_alphaChanged)
    {
        m_mesh.SetParameters(m_parameters);
        Color color = GetTemplate()->GetColor() * m_mesh.GetParameters().m_color;
        color.m_a *= m_alpha;
        m_mesh.SetColor(color);
    }
    if (m_actor->HaveBoundsChanged())
        m_mesh.SetArea(Aabb(reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMin()), reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMax())));
    UpdateWave();
    if (m_actor->HaveBoundsChanged() || m_transformChanged)
        UpdateTransform();
}

Vec2 MaterialGraphicComponent::GetAnchorOffset(const Vec2& size, u32 anchor) const
{
    Vec2 half = MultiplyAll(size, 0.5f);
    Vec2 result = Vec2::c_zero;
    switch (anchor)
    {
    case Anchor_TopLeft:
        result = half;
        break;
    case Anchor_Center:
        result = Vec2::c_zero;
        break;
    case Anchor_Left:
        result.m_x = half.m_x;
        break;
    case Anchor_Right:
        result.m_x = -half.m_x;
        break;
    case Anchor_Top:
        result.m_y = half.m_y;
        break;
    case Anchor_TopRight:
        result.m_x = -half.m_x;
        result.m_y = half.m_y;
        break;
    case Anchor_Bottom:
        result.m_y = -half.m_y;
        break;
    case Anchor_BottomLeft:
        result.m_x = half.m_x;
        result.m_y = -half.m_y;
        break;
    case Anchor_BottomRight:
        result.m_x = -half.m_x;
        result.m_y = -half.m_y;
        break;
    case Anchor_Custom:
        return m_customAnchor;
    }
    result.m_y *= -1.0f;
    return result;
}

void MaterialGraphicComponent::UpdateBounds()
{
    FloatPair size = m_size.Load();
    FloatPair scale = m_actor->GetScale().Load();
    FloatPair half = Multiply(Multiply2(size, scale), 0.5f);
    Aabb bounds;
    bounds.SetCorners(Negate(half), half);
    bounds.RotateAroundCenter(m_actor->GetAngle());
    Vec2 anchor = GetAnchorOffset(m_size, m_anchor);
    Vec3 move = -Vec3(GetTemplate()->GetOffset().m_x, GetTemplate()->GetOffset().m_y, 0.0f) + Vec3(anchor.m_x, anchor.m_y, 0.0f);
    m_actor->ToWorld(move);
    bounds.Move(reinterpret_cast<const Vec2&>(move));
    m_actor->AddToBounds(bounds);
    m_mesh.SetBounds(bounds, m_actor->GetDepth());
}

// If the anchor changed, the actor is moved so that the picture stays where it is
void MaterialGraphicComponent::UpdateTransform()
{
    Vec3 scale(m_actor->GetScale().m_x * (m_actor->IsFlipped() ? -1.0f : 1.0f), m_actor->GetScale().m_y, 1.0f);
    Matrix44 scaling;
    scaling.SetScale(scale);
    if (m_lastScale != scale)
        m_lastScale = scale;
    Matrix44 translation;
    translation.SetTranslation(m_actor->GetPosition());

    f32 angleX = m_angleX + m_extraAngles.m_x;
    f32 angleY = m_angleY + m_extraAngles.m_y;
    f32 angleZ = m_actor->GetAngle();
    Matrix44 rotationX, rotationY, rotationZ, rotation;
    rotationX.SetRotationX(angleX);
    rotationY.SetRotationY(angleY);
    rotationZ.SetRotationZ(angleZ);
    MultiplyTransforms(rotation, rotationX, rotationY);
    MultiplyTransforms(rotation, rotation, rotationZ);

    Vec2 anchor = GetAnchorOffset(m_size, m_anchor);
    Vec3 offset;
    reinterpret_cast<Vec2&>(offset).Store(Negate(anchor.Load()));
    offset.m_z = 0.0f;
    Matrix44 origin;
    origin.SetTranslation(-offset);
    Matrix44 transform;
    Multiply(transform, origin, scaling);
    Multiply(transform, transform, rotation);
    Multiply(transform, transform, translation);
    m_mesh.SetTransform(transform);

    if (m_oldAnchor != m_anchor || (m_anchor == Anchor_Custom && offset != m_anchorOffset))
    {
        Vec3 from = GetXyz(Transform(GetXyz(Transform(m_anchorOffset, scaling)), rotation)) + m_actor->GetPosition();
        Vec3 to = GetXyz(Transform(GetXyz(Transform(offset, scaling)), rotation)) + m_actor->GetPosition();
        Vec3 move = to - from;

        // The children don't move
        Map<Actor*, Vec3> positions;
        Vector<ObjectReference>& children = m_actor->GetChildren().GetAll();
        for (Vector<ObjectReference>::Iterator i = children.begin(); i != children.end(); ++i)
        {
            Actor* child = static_cast<Actor*>((*i).Get());
            Vec3 position = child->GetPosition();
            positions.InsertNew(Pair<Actor*, Vec3>(child, position));
        }
        m_actor->Pickable::MoveTo(m_actor->GetPosition() + move);
        m_actor->SetInitialPosition(m_actor->GetInitialPosition() + move);
        for (Map<Actor*, Vec3>::Iterator i = positions.GetBegin(); i != positions.GetEnd(); ++i)
        {
            Pair<Actor*, Vec3> child = *i;
            child.m_first->MoveTo(child.m_second);
        }
    }
    m_anchorOffset = offset;
    m_oldAnchor = m_anchor;
    UpdateBounds();
    m_transformChanged = 0;
}

void MaterialGraphicComponent::UpdateWave()
{
    if (m_wave)
    {
        const Material& material = m_mesh.GetMaterial(0);
        if (material.HasWave())
        {
            u32 count = m_wave->m_vertices.size();
            u32 i = 0;
            if (count)
            {
                for (; i < count; ++i)
                {
                    f32 time = GetSystem()->GetSeconds();
                    f32 x = Sin(material.GetWaveSpeed() * time + m_wave->m_phases[i]);
                    Vec3 offset = x * material.GetWaveSize();
                    m_wave->m_vertices[i].m_position = m_wave->m_positions[i] + m_wave->m_factors[i] * offset;
                }
            }
            void* data = NULL;
            m_mesh.LockVertices(data);
            CopyMemory(data, &m_wave->m_vertices[0], count * sizeof(MeshVertex));
            m_mesh.UnlockVertices();
        }
    }
}

static inline f32 Absf(f32 x) { return f32(__fabs(x)); }

void MaterialGraphicComponent::SetExtraAngles(f32 x, f32 y)
{
    if (Absf(m_extraAngles.m_x - x) > 0.00001f || Absf(m_extraAngles.m_y - y) > 0.00001f)
    {
        m_extraAngles.m_x = x;
        m_extraAngles.m_y = y;
        m_transformChanged = 1;
    }
}

Texture* MaterialGraphicComponent::GetTexture() const { return m_mesh.GetMaterial(0).GetTexture(0).Get(); }

void MaterialGraphicComponent::RecreateShape()
{
    m_mesh.ClearParts();
    m_mesh.SetFlags(0);
    CreateShape();
}

void MaterialGraphicComponent::CreateShape()
{
    static const u32 c_atlasTextures[] = { 0, 4, 6, 7 };

    m_material.Load(m_actor->GetResources());
    m_mesh.DestroyBuffers(1);
    u32 kind = m_material.GetAtlasTexture();
    kind = kind > 3 ? 0 : kind;
    if (!m_material.GetAtlasPath().IsDefault())
    {
        const TextureAtlas* atlas = Singleton<Object2EC>::s_instance->GetAtlas(m_material.GetAtlasPath());
        if (atlas)
            CreateShape(atlas);
    }
    else
    {
        Texture* texture = m_material.GetTexture(c_atlasTextures[kind]).Get();
        if (texture)
        {
            if (texture->NeedsUnk2D877C())
                texture->Unk2D877C();
            if (texture->GetAtlas())
                CreateShape(texture->GetAtlas());
            else
                CreateRectangle();
        }
        else
            CreateRectangle();
    }
}

void MaterialGraphicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeColor(NULL, m_color);
    serializer.SerializeF32(NULL, m_unk2EC);
}

MaterialGraphicComponent_Template::MaterialGraphicComponent_Template() : m_color(Color::White()), m_unk2EC(0.0f)
{
    ++s_waitingTemplateCount;
}

bbool MaterialGraphicComponent_Template::Load(bbool unk)
{
    --s_waitingTemplateCount;
    bbool result = GraphicComponent_Template::Load(unk);
    if (!m_material.GetTexturePath(0).Get().IsDefault())
        m_material.Load(m_actorTemplate->GetResourceSet());
    return result;
}

void MaterialGraphicComponent_Template::Unload(bbool unk)
{
    if (!m_material.GetTexturePath(0).Get().IsDefault())
        m_material.Unload(m_actorTemplate->GetResourceSet());
    GraphicComponent_Template::Unload(unk);
}

}  // namespace engine

#include "TextureGraphicComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Scene.h"
#include "Serializer.h"
#include "Texture.h"

namespace engine {

void TextureGraphicComponent::Serialize(Serializer& serializer, u32 flags)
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

void TextureGraphicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
            serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
        serializer.EndCondition();
        serializer.BeginEnum(NULL, m_anchor);
        DescribeEnumValue(serializer, Anchor_TopLeft);
        DescribeEnumValue(serializer, Anchor_Center);
        DescribeEnumValue(serializer, Anchor_Left);
        DescribeEnumValue(serializer, Anchor_Right);
        DescribeEnumValue(serializer, Anchor_Top);
        DescribeEnumValue(serializer, Anchor_TopRight);
        DescribeEnumValue(serializer, Anchor_Bottom);
        DescribeEnumValue(serializer, Anchor_BottomLeft);
        DescribeEnumValue(serializer, Anchor_BottomRight);
        serializer.EndEnum();
        SerializeMember(serializer, m_material, flags);
        serializer.SerializeU32(NULL, m_atlasIndex);
    }
    serializer.EndCondition();
}

TextureGraphicComponent::TextureGraphicComponent() : m_atlasIndex(-1), m_rotation(Vec3::c_zero), m_anchor(Anchor_Center), m_isVisible(1) {}

TextureGraphicComponent::~TextureGraphicComponent() {}

inline void TextureGraphicComponent::UpdatePlace()
{
    m_quad.m_size = Vec2::c_zero;
    if (m_shownMaterial.GetTexture(0).IsValid())
        m_quad.m_size = GetTemplate()->GetSize();
    m_quad.m_position = -Vec3(GetTemplate()->GetOffset().m_x, GetTemplate()->GetOffset().m_y, 0.0f);
    Vec2 anchor = GetAnchorOffset(m_quad.m_size);
    m_quad.m_position += Vec3(anchor.m_x, anchor.m_y, 0.0f);
    m_actor->ToWorld(m_quad.m_position);
}

void TextureGraphicComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    u32 unk = GetTemplate()->GetUnk168();
    if (GetTexturePath().IsDefault())
        SetMaterial(GetTemplate()->GetMaterial());
    else
    {
        m_material.Load(m_actor->GetResources());
        SetMaterial(m_material);
        unk = m_material.GetUnkA4();
    }
    m_rotation = GetTemplate()->GetRotation();
    m_quad.m_unk2C = unk;
    UpdatePlace();
    m_quad.m_position.m_z = 0.0f;
    m_quad.m_size = m_quad.m_size * m_actor->GetScale();
    m_actor->AddListener(EventShow::c_id, this);
    UpdateBounds();
}

void TextureGraphicComponent::Unload()
{
    if (!GetTexturePath().IsDefault())
        m_material.Unload(m_actor->GetResources());
    GraphicComponent::Unload();
}

void TextureGraphicComponent::SetTexturePath(const Path& x)
{
    if (!(GetTexturePath() == x))
    {
        if (m_actor && !GetTexturePath().IsDefault())
            m_material.Unload(m_actor->GetResources());
        m_material.GetTexturePath(0).Set(x);
        if (m_actor && !GetTexturePath().IsDefault())
            m_material.Load(m_actor->GetResources());
        SetMaterial(m_material);
    }
}

void TextureGraphicComponent::Unk8C() { SetShape(m_atlasIndex); }

bbool TextureGraphicComponent::SetShape(s32 index)
{
    bbool result = 0;
    Texture* texture = m_shownMaterial.GetTexture(0).Get();
    if (texture)
    {
        if (texture->NeedsUnk2D877C())
            texture->Unk2D877C();
        const TextureAtlas* atlas = texture->GetAtlas();
        if (atlas && atlas->HasShape(index))
        {
            m_quad.m_texturePositions = *atlas->GetShape(index);
            result = 1;
        }
    }
    if (m_quad.m_texturePositions.size() > 1)
    {
        m_picture.m_textureMin = m_quad.m_texturePositions[0];
        m_picture.m_textureMax = m_quad.m_texturePositions[1];
    }
    return result;
}

void TextureGraphicComponent::SetMaterial(const Material& x)
{
    m_shownMaterial = x;
    m_quad.SetMaterial(&m_shownMaterial);
    m_picture.m_texture = m_shownMaterial.GetTexture(0).Get();
}

void TextureGraphicComponent::Draw(void* views)
{
    if (m_isVisible)
    {
        if (m_unk38)
            GetGfx()->m_worlds.Unk2AFC4C(views, &m_quad, m_actor->GetPosition().m_z + GetTemplate()->GetDepth(), ObjectReference::c_none,
                                         m_actor->GetScene()->GetRenderWorld());
        else
            GetGfx()->m_worlds.AddMesh(views, &m_quad, m_actor->GetPosition().m_z + GetTemplate()->GetDepth(), m_actor->GetHandle(),
                                       m_actor->GetScene()->GetRenderWorld());
    }
}

static const f32 c_pi = 3.1415927f;

void TextureGraphicComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    PrimitiveParameters parameters(m_parameters.m_color, m_parameters.m_unk10, m_actor->GetFlatBounds());
    m_quad.SetParameters(parameters);
    Color color = GetTemplate()->GetColor() * parameters.m_color;
    color.m_a *= m_alpha;
    m_quad.m_color = ColorInteger(color);
    UpdatePlace();
    m_quad.m_size = m_quad.m_size * m_actor->GetScale();
    m_quad.m_rotation.m_x = m_rotation.m_x + (m_actor->IsFlipped() ? c_pi : 0.0f);
    m_quad.m_rotation.m_y = m_rotation.m_y;
    m_quad.m_rotation.m_z = m_actor->GetAngle() + m_rotation.m_z + (m_actor->IsFlipped() ? c_pi : 0.0f);
    m_rotation += time * GetTemplate()->GetRotationSpeed();
    UpdateBounds();
    m_quad.QuadParameters::SetArea(m_actor->GetFlatBounds());
}

Vec2 TextureGraphicComponent::GetAnchorOffset(const Vec2& size) const
{
    Vec2 result = Vec2::c_zero;
    Vec2 half = MultiplyAll(size, 0.5f);
    switch (m_anchor)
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
    }
    result.m_y *= -1.0f;
    return result;
}

void TextureGraphicComponent::UpdateBounds()
{
    FloatPair half = Multiply(m_quad.m_size.Load(), 0.5f);
    Aabb bounds;
    bounds.SetCorners(Negate(half), half);
    bounds.RotateAroundCenter(m_actor->GetAngle());
    bounds.Move(reinterpret_cast<const Vec2&>(m_quad.m_position));
    m_actor->AddToBounds(bounds);
}

void TextureGraphicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TextureGraphicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeColor(NULL, m_color);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_rotation.m_x));
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_rotation.m_y));
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_rotation.m_z));
    serializer.SerializeF32(NULL, m_rotationSpeed.m_x);
    serializer.SerializeF32(NULL, m_rotationSpeed.m_y);
    serializer.SerializeF32(NULL, m_rotationSpeed.m_z);
    serializer.SerializeVec2(NULL, m_size);
    serializer.SerializeF32(NULL, m_depth);
}

TextureGraphicComponent_Template::TextureGraphicComponent_Template()
    : m_color(Color::White()), m_rotation(0.0f, 0.0f, 0.0f), m_rotationSpeed(0.0f, 0.0f, 0.0f), m_size(Vec2::c_one), m_depth(0.0f)
{
}

bbool TextureGraphicComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    if (!m_material.GetTexturePath(0).Get().IsDefault())
        m_material.Load(m_actorTemplate->GetResourceSet());
    return result;
}

void TextureGraphicComponent_Template::Unload(bbool unk)
{
    if (!m_material.GetTexturePath(0).Get().IsDefault())
        m_material.Unload(m_actorTemplate->GetResourceSet());
    GraphicComponent_Template::Unload(unk);
}

}  // namespace engine

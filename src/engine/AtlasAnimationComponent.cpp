#include "AtlasAnimationComponent.h"

#include "Actor.h"
#include "Scene.h"
#include "Serializer.h"
#include "Transform2.h"

namespace engine {

void AtlasAnimationComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AtlasAnimationComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

AtlasAnimationComponent::AtlasAnimationComponent() : m_frame(0), m_frameCount(0), m_time(0.0f) {}

AtlasAnimationComponent::~AtlasAnimationComponent() {}

void AtlasAnimationComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    m_quads.Init(GetTemplate()->GetMaterial(), 1);
    UpdateCorners();
    UpdateBounds();
}

void AtlasAnimationComponent::Draw(void* view)
{
    PrimitiveParameters parameters = m_parameters;
    f32 alpha = m_alpha;
    parameters.m_color.m_a = parameters.m_color.m_a * alpha;
    m_quads.SetParameters(parameters);
    m_quads.Add(m_frame, m_corners[0], m_corners[1], m_corners[2], m_corners[3], 0xFFFFFFFF, 0.0f);
    RenderWorld* world = m_actor->GetScene()->GetRenderWorld();
    m_quads.Draw(view, m_actor->GetDepth(), m_actor->GetHandle(), world);
}

void AtlasAnimationComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    if (!m_frameCount)
        m_frameCount = m_quads.GetFrameCount();
    else
    {
        UpdateCorners();
        if (time)
            UpdateFrame(time);
    }
    UpdateBounds();
}

// Where something is, without a scale
struct Placement {
    Placement(const Vec2& position, f32 angle, bbool flip) { Set(position, GetDirection(angle), flip); }
    void Set(const Vec2& position, const Vec2& direction, bbool flip)
    {
        m_position = position;
        m_xAxis = Rotate(Vec2::c_right, direction);
        m_yAxis = GetNormal(m_xAxis);
        if (flip)
            m_xAxis = m_xAxis * -1.0f;
    }

    Vec2 Transform(const Vec2& x) const
    {
        register const Placement* self = this;
        register FloatPair a, b, v = x.Load(), result;
        asm
        {
            psq_l a, 0(self), 0, 0
            psq_l b, 8(self), 0, 0
            ps_muls0 result, a, v
            ps_madds1 result, b, v, result
        }
        return Add(m_position.Load(), result);
    }

    Vec2 m_xAxis;
    Vec2 m_yAxis;
    Vec2 m_position;
};

void AtlasAnimationComponent::UpdateCorners()
{
    const AtlasAnimationComponent_Template* t = GetTemplate();
    const Pickable* actor = m_actor;
    const Vec2& scale = actor->GetScale();
    bbool flip = actor->IsFlipped();
    f32 x = 0.5f * t->GetWidth() * scale.m_x;
    f32 y = 0.5f * t->GetHeight() * scale.m_y;
    Vec2 offset = t->GetOffset() * scale;
    Vec2 topLeft = Vec2(-x, y) + offset;
    Vec2 bottomLeft = Vec2(-x, -y) + offset;
    Vec2 bottomRight = Vec2(x, -y) + offset;
    Vec2 topRight = Vec2(x, y) + offset;
    Placement place(reinterpret_cast<const Vec2&>(m_actor->GetPosition()), m_actor->GetAngle() + t->GetAngle(), flip);
    m_corners[0] = place.Transform(topLeft);
    m_corners[1] = place.Transform(bottomLeft);
    m_corners[2] = place.Transform(bottomRight);
    m_corners[3] = place.Transform(topRight);
}

// What is left of x after a multiple of period
static inline f32 GetRest(f32 x, f32 period)
{
    s32 count = s32(x / period);
    count = x >= 0.0f ? count : count - 1;
    f32 rest = x - period * f32(count);
    bbool isOutside = rest <= 0.0f || rest >= period;
    if (isOutside)
        rest = 0.0f;
    return rest;
}

void AtlasAnimationComponent::UpdateFrame(f32 time)
{
    m_time += time * GetTemplate()->GetFrameRate();
    u32 frames = u32(m_time / time);
    if (frames)
        m_time = GetRest(m_time, f32(frames) * time);
    m_frame = (m_frame + frames) % m_frameCount;
}

void AtlasAnimationComponent::UpdateBounds()
{
    Aabb bounds(m_corners[0]);
    bounds.Add(m_corners[1]);
    bounds.Add(m_corners[2]);
    bounds.Add(m_corners[3]);
    m_actor->AddToBounds(bounds);
}

void AtlasAnimationComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AtlasAnimationComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_atlas.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_atlas, flags);
    serializer.SerializeF32(NULL, m_frameRate);
    serializer.SerializeF32(NULL, m_width);
    serializer.SerializeF32(NULL, m_height);
}

AtlasAnimationComponent_Template::AtlasAnimationComponent_Template() : m_width(1.0f), m_height(1.0f), m_frameRate(1.0f) {}

bbool AtlasAnimationComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    m_atlas.Load(m_actorTemplate->GetResourceSet());
    return result;
}

void AtlasAnimationComponent_Template::Unload(bbool unk)
{
    m_atlas.Unload(m_actorTemplate->GetResourceSet());
    GraphicComponent_Template::Unload(unk);
}

}  // namespace engine

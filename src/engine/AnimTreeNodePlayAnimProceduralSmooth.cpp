#include "AnimTreeNodePlayAnimProceduralSmooth.h"

#include "FloatMath.h"

namespace engine {

void AnimTreeNodePlayAnimProceduralSmooth::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnimProceduralSmooth::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void AnimTreeNodePlayAnimProceduralSmooth::Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x) { Super::Init(context, x); }

void AnimTreeNodePlayAnimProceduralSmooth::UpdatePosition(f32 time, const Vector<ActorInput>& inputs)
{
    f32 position = GetTemplate()->GetPosition().Get(inputs, m_animation.GetPosition(), time);
    if (m_position < 0.0f)
        m_position = position;
    else
    {
        f32 distance = position - m_position;
        f32 acceleration = distance * GetTemplate()->GetStiffness() - m_velocity * GetTemplate()->GetDamping();
        m_velocity += acceleration * time;
        m_position += m_velocity * time;
        m_position = Clamp(m_position, 0.0f, 1.0f);
    }
    m_animation.SetControlledPosition(m_position);
}

void AnimTreeNodePlayAnimProceduralSmooth::Begin(const Vector<ActorInput>& inputs)
{
    Super::Begin(inputs);
    m_velocity = 0.0f;
    m_position = GetTemplate()->GetStart();
}

void AnimTreeNodePlayAnimProceduralSmooth_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnimProceduralSmooth_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_start);
    serializer.SerializeF32(NULL, m_stiffness);
    serializer.SerializeF32(NULL, m_damping);
}

}  // namespace engine

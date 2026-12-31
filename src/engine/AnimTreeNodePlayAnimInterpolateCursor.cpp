#include "AnimTreeNodePlayAnimInterpolateCursor.h"

#include "FloatMath.h"

namespace engine {

void AnimTreeNodePlayAnimInterpolateCursor::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnimInterpolateCursor::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void AnimTreeNodePlayAnimInterpolateCursor::Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x) { Super::Init(context, x); }

void AnimTreeNodePlayAnimInterpolateCursor::UpdatePosition(f32 time, const Vector<ActorInput>& inputs)
{
    f32 position = GetTemplate()->GetPosition().Get(inputs, m_animation.GetPosition(), time);
    f32 start = GetTemplate()->GetStart();
    f32 duration = GetTemplate()->GetDuration();
    if (duration)
    {
        m_time = Min(m_time + time, duration);
        position = Mix(start, position, m_time / duration);
    }
    if (m_animation.IsLooped())
        position = Modulo(position, 1.0f);
    else
        position = Clamp(position, 0.0f, 1.0f);
    m_animation.SetControlledPosition(position);
}

void AnimTreeNodePlayAnimInterpolateCursor::Begin(const Vector<ActorInput>& inputs)
{
    Super::Begin(inputs);
    m_time = 0.0f;
}

void AnimTreeNodePlayAnimInterpolateCursor_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnimInterpolateCursor_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_duration);
    serializer.SerializeF32(NULL, m_start);
}

}  // namespace engine

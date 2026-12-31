#include "AnimTreeNodePlayAnim.h"

#include "FloatMath.h"

namespace engine {

void AnimTreeNodePlayAnim::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnim::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void AnimTreeNodePlayAnim::Start(AnimTreeResult::Context& context)
{
    const StringId& animation = GetTemplate()->GetAnimation();
    if (animation.IsValid())
    {
        s32 track = context.m_set->FindTrack(animation);
        if (track != -1)
        {
            m_animation.SetSet(context.m_set);
            m_animation.SetTrack(track, 0.0f);
            if (GetTemplate()->GetPosition().IsUsed())
                m_animation.SetControlled(1);
        }
    }
}

void AnimTreeNodePlayAnim::MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    UpdatePosition(time, inputs);
    UpdateSpeed(time, inputs);

    static AnimTreeResult::Entry s_entry;
    s_entry.m_animation = NULL;
    s_entry.m_events.Clear();
    if (!m_isFirst)
    {
        if (time)
            m_animation.Update(time, GetTemplate()->SendsEvents() ? &s_entry.m_events : NULL);
        else
            m_animation.Update(0.0f, NULL);
    }
    else
    {
        m_isFirst = 0;
    }
    s_entry.m_unk1C = GetTemplate()->GetUnk78();
    s_entry.m_sendsEvents = GetTemplate()->SendsEvents();
    s_entry.m_weight = 1.0f;
    s_entry.m_animation = &m_animation;
    result.m_entries.push_back(s_entry);
    result.m_isLooped = m_animation.IsLooped();
    if (result.m_isLooped)
        result.m_isFinished = 0;
    else
        result.m_isFinished = m_animation.IsFinished();
    result.m_position = m_animation.GetPosition();
}

void AnimTreeNodePlayAnim::UpdatePosition(f32 time, const Vector<ActorInput>& inputs)
{
    const InputFunction& function = GetTemplate()->GetPosition();
    if (function.IsUsed())
    {
        f32 position = function.Get(inputs, m_animation.GetPosition(), time);
        if (m_animation.IsLooped())
            position = Modulo(position, 1.0f);
        else
            position = Clamp(position, 0.0f, 1.0f);
        m_animation.SetControlledPosition(position);
    }
}

void AnimTreeNodePlayAnim::UpdateSpeed(f32 time, const Vector<ActorInput>& inputs)
{
    const InputFunction& function = GetTemplate()->GetSpeed();
    if (function.IsUsed())
        m_animation.SetSpeed(function.Get(inputs, m_animation.GetSpeed(), time));
}

void AnimTreeNodePlayAnim::Begin(const Vector<ActorInput>& inputs)
{
    m_isFirst = !GetTemplate()->GetPosition().IsUsed();
    m_animation.GoToStart();
}

bbool AnimTreeNodePlayAnim::IsValid()
{
    if (GetTemplate()->GetAnimation() == StringId(StringId::s_invalid))
        return 0;
    return m_animation.GetTrack() != NULL;
}

void AnimTreeNodePlayAnim::SetReversed(bbool x) { m_animation.SetReversed(x); }

bbool AnimTreeNodePlayAnim::IsReversed() const { return m_animation.IsReversed(); }

const char* AnimTreeNodePlayAnim::GetTypeName() { return NULL; }

const char* AnimTreeNodePlayAnim_Template::GetTypeName() { return NULL; }

void AnimTreeNodePlayAnim_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodePlayAnim_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_animation);
    serializer.SerializeS32(NULL, m_unk78);
    serializer.SerializeS32(NULL, m_sendsEvents);
    SerializeMember(serializer, m_position, flags);
    SerializeMember(serializer, m_speed, flags);
}

}  // namespace engine

#pragma inline_depth(7)
#include "Animation3DTreeNodePlayAnim.h"

#include "FloatMath.h"

namespace engine {

void Animation3DTreeNodePlayAnim::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DTreeNodePlayAnim::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void Animation3DTreeNodePlayAnim::Start(Animation3DTreeResult::Context& context)
{
    m_animation.SetSet(context.m_set);
    if (GetTemplate()->GetAnimation() == StringId(""))
    {
        m_animation.SetTrack(-1);
    }
    else
    {
        s32 track = context.m_set->FindTrack(GetTemplate()->GetAnimation());
        if (track == -1)
            return;
        m_animation.SetTrack(track);
    }
    if (GetTemplate()->GetPosition().IsUsed())
        m_animation.SetControlled(1);
}

void Animation3DTreeNodePlayAnim::DestroyInBlock() { m_animation.Free(); }

void Animation3DTreeNodePlayAnim::MakeResult(f32 time, const Vector<ActorInput>& inputs, Animation3DTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    UpdatePosition(time, inputs);
    UpdateSpeed(time, inputs);

    static Animation3DTreeResult::Entry s_entry;
    s_entry.m_states.clear();
    s_entry.m_track = NULL;
    m_animation.Update(time);
    m_animation.UpdateStates(s_entry.m_states);
    s_entry.m_weight = 1.0f;
    s_entry.m_track = m_animation.GetTrack();
    s_entry.m_time = m_animation.GetTime();
    s_entry.m_isMoved = m_animation.GetUnk20();
    s_entry.m_last = m_animation.GetLastStates();
    result.m_entries.push_back(s_entry);
    if (s_entry.m_track)
        result.m_isLooped = s_entry.m_track->m_definition->m_isLooped;
    if (result.m_isLooped)
        result.m_isFinished = 0;
    else
        result.m_isFinished = m_animation.IsFinished();
}

void Animation3DTreeNodePlayAnim::UpdatePosition(f32 time, const Vector<ActorInput>& inputs)
{
    if (GetTemplate()->GetPosition().IsUsed())
    {
        f32 position;
        if (GetTemplate()->GetPosition().GetInput() == StringId("frameStartOffset"))
        {
            // The input is only the start
            position = m_animation.GetControlledPosition();
            const Animation3DTrack* track = m_animation.GetTrack();
            if (track)
            {
                f32 start = track->m_definition->m_start;
                f32 end = track->m_definition->m_end;
                position += time / (end - start);
            }
        }
        else
        {
            position = GetTemplate()->GetPosition().Get(inputs, m_animation.GetPosition(), time);
        }
        if (m_animation.IsLooped())
            position = Modulo(position, 1.0f);
        else
            position = Clamp(position, 0.0f, 1.0f);
        m_animation.SetControlledPosition(position);
    }
}

void Animation3DTreeNodePlayAnim::UpdateSpeed(f32 time, const Vector<ActorInput>& inputs)
{
    f32 speed = m_animation.GetSpeed();
    m_animation.SetSpeed(speed);
    if (GetTemplate()->GetSpeed().IsUsed())
        m_animation.SetSpeed(GetTemplate()->GetSpeed().Get(inputs, speed, time));
}

void Animation3DTreeNodePlayAnim::Begin(const Vector<ActorInput>& inputs)
{
    if (GetTemplate()->GetPosition().IsUsed() && GetTemplate()->GetPosition().GetInput() == StringId("frameStartOffset"))
    {
        f32 position = GetTemplate()->GetPosition().Get(inputs, 0.0f, 0.0f);
        if (m_animation.IsLooped())
            position = Modulo(position, 1.0f);
        else
            position = Clamp(position, 0.0f, 1.0f);
        m_animation.SetControlledPosition(position);
    }
    else
    {
        m_animation.GoToStart();
    }
}

bbool Animation3DTreeNodePlayAnim::IsValid()
{
    if (GetTemplate()->GetAnimation() == StringId(StringId::s_invalid))
        return 0;
    return m_animation.HasSet();
}

void Animation3DTreeNodePlayAnim_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DTreeNodePlayAnim_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeId(NULL, m_animation);
    SerializeMember(serializer, m_position, flags);
    SerializeMember(serializer, m_speed, flags);
}

}  // namespace engine

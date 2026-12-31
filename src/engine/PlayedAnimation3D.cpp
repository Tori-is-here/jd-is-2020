#include "Animation3D.h"

#include "FloatMath.h"

#include <math.h>

namespace engine {

// The nearest whole number
static inline f32 Round(f32 x) { return f32(floor(x + 0.5f)); }

// What is left after whole lengths
static inline f32 Modulo(f32 x, f32 length)
{
    s32 count = s32(x / length);
    count = x >= 0.0f ? count : count - 1;
    f32 rest = x - length * f32(count);
    bbool isOutside = rest <= 0.0f || rest >= length;
    return isOutside ? 0.0f : rest;
}

PlayedAnimation3D::PlayedAnimation3D(Animation3DSet* set)
    : m_set(set), m_track(-1), m_speed(1.0f), m_time(0.0f), m_position(0.0f), m_isControlled(0), m_isLooped(0), m_isReversed(0), m_unk20(0)
{
}

void PlayedAnimation3D::SetTrack(s32 x)
{
    m_track = x;
    Animation3DTrack* track = GetTrack();
    if (track)
    {
        m_isControlled = track->m_definition->IsControlled();
        m_isLooped = track->m_definition->m_isLooped;
        m_speed = track->m_definition->m_speed;
        m_isReversed = track->m_definition->m_isReversed;
        GoToStart();
    }
}

Animation3DTrack* PlayedAnimation3D::GetTrack() const { return m_set ? m_set->GetTrack(m_track) : NULL; }

bbool PlayedAnimation3D::IsFinished() const
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return 1;
    f32 frame = 1.0f / track->m_definition->GetFrameRate();
    if (m_isReversed)
    {
        f32 start = Round(track->m_definition->m_start / frame);
        return Round(m_time / frame) <= start;
    }
    f32 end = Round(track->m_definition->m_end / frame);
    return Round(m_time / frame) >= end;
}

void PlayedAnimation3D::GoToStart()
{
    m_time = GetStart();
    m_states.clear();
}

f32 PlayedAnimation3D::GetStart() const
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return 0.0f;
    return m_isReversed ? track->m_definition->m_end : track->m_definition->m_start;
}

void PlayedAnimation3D::Update(f32 time)
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return;
    m_unk20 = 0;
    if (!m_isControlled)
    {
        f32 step = time * track->m_definition->m_speed;
        if (track->m_definition->m_isReversed)
            SetTime(m_time - step);
        else
            SetTime(m_time + step);
    }
    else
    {
        f32 start = track->m_definition->m_start;
        f32 end = track->m_definition->m_end;
        SetTime(m_position * (end - start));
    }
}

void PlayedAnimation3D::SetTime(f32 time)
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return;
    f32 length, start, end;
    start = track->m_definition->m_start;
    end = track->m_definition->m_end;
    length = end - start;
    m_time = time;
    if (!m_isReversed && m_time >= end)
    {
        if (m_isLooped)
            end = start + Modulo(m_time - start, length);
        m_time = end;
    }
    else if (m_isReversed && m_time <= start)
    {
        if (m_isLooped)
            start = start + Modulo(m_time + length - start, length);
        m_time = start;
    }
}

f32 PlayedAnimation3D::GetPosition() const
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return 0.0f;
    f32 time = m_time - GetStart();
    f32 start = track->m_definition->m_start;
    f32 end = track->m_definition->m_end;
    f32 length = end - start;
    return AbsSingle(time) / length;
}

void PlayedAnimation3D::UpdateStates(Vector<Animation3D::TrackState>& states)
{
    const Animation3DTrack* track = GetTrack();
    if (!track)
        return;
    m_last = m_states;
    u32 frame = u32(Round(m_time / (1.0f / track->m_definition->GetFrameRate())));
    track->m_definition->GetAnimation()->UpdateTracks(states, frame);
    m_states = states;
}

void PlayedAnimation3D::Free()
{
    m_states.Release();
    m_last.Release();
}

}  // namespace engine

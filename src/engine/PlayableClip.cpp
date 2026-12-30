#include "PlayableClip.h"

#include "Engine.h"

namespace engine {

PlayableClip::PlayableClip(const PlayRange& range, u32 set, Playable* playable)
    : m_range(range), m_playable(playable), m_state(State_Closed), m_set(set), m_isEnabled(true), m_openCount(0)
{
}

PlayableClip::~PlayableClip()
{
    GetSound()->m_trackPlayers->RemoveClip(this);
    delete m_playable;
    m_playable = NULL;
}

void PlayableClip::Update(const TapeTime& time)
{
    Beat beat = GetBeat(time);
    bbool isNeeded = IsNeeded(beat);
    bbool isInside = IsInside(beat);
    switch (m_state)
    {
    case State_Closed:
        if (isNeeded)
        {
            m_playable->Open(m_range, m_set, this);
            m_state = State_Opening;
            ++m_openCount;
        }
        break;
    case State_Opening:
        if (m_playable->IsReady())
            m_state = State_Ready;
        if (!isNeeded && m_playable->NeedsReset())
        {
            m_playable->Reset();
            m_state = State_Resetting;
        }
        break;
    case State_Ready:
        if (isInside)
        {
            m_playable->Start();
            m_state = State_Playing;
        }
        if (!isNeeded)
        {
            m_playable->Close();
            m_state = State_Closing;
        }
        break;
    case State_Playing:
        if (!isInside)
        {
            m_playable->Stop();
            m_state = State_Ready;
        }
        break;
    case State_Closing:
        if (m_playable->IsClosed())
            m_state = State_Closed;
        break;
    case State_Resetting:
        if (m_playable->IsReset())
            m_state = State_Closed;
        break;
    case State_Seeking:
        if (m_playable->IsSeekDone())
            m_state = State_Playing;
        break;
    }
    if (m_state != State_Closed)
        m_playable->Update(beat);
}

void PlayableClip::Seek(const TapeTime& time)
{
    Beat beat = GetBeat(time);
    if (IsInside(beat) && m_state == State_Playing)
    {
        m_playable->Seek(beat);
        m_state = State_Seeking;
    }
    if (IsNeeded(beat) && m_state == State_Ready)
    {
        m_playable->Close();
        m_state = State_Closing;
    }
    else if (m_playable->NeedsReset() && IsNeeded(beat) && m_state == State_Opening)
    {
        m_playable->Reset();
        m_state = State_Resetting;
    }
    Update(time);
}

bbool PlayableClip::IsReady(const TapeTime& time)
{
    Beat beat = GetBeat(time);
    if (!IsNeeded(beat))
        return 1;
    if (IsInside(beat))
        return m_state == State_Playing;
    return m_state == State_Ready;
}

bbool PlayableClip::IsPlaying(SceneId scene) { return m_playable->IsPlaying(scene); }

void PlayableClip::Disable() { m_isEnabled = false; }

Beat PlayableClip::GetBeat(const TapeTime& time) const
{
    return m_range.GetStart() + (time.m_beat - Beat((m_range.m_tapeStart - time.m_musicStart).GetValue()));
}

bbool PlayableClip::IsNeeded(Beat beat) const
{
    if (!m_isEnabled)
        return 0;
    if (beat >= m_range.GetStart() - m_range.GetPreload() && beat <= m_range.GetEnd() + m_range.GetPreload())
        return 1;
    return 0;
}

bbool PlayableClip::IsInside(Beat beat) const
{
    if (!IsNeeded(beat))
        return 0;
    if (beat >= m_range.GetStart() && beat <= m_range.GetEnd())
        return 1;
    return 0;
}

// The game never calls this
String8 PlayableClip::GetDescription() const { return m_playable->GetDescription(m_range); }

// The game never calls this
String8 PlayableClip::GetName() const { return m_playable->GetName(); }

bbool PlayableClip::IsDone() const
{
    if (m_isEnabled)
        return 0;
    return m_state == State_Closed;
}

}  // namespace engine

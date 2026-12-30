#include "BrickPlayer.h"

#include "Engine.h"
#include "Sort.h"

namespace engine {

struct MusicPosition {
    Beat m_beat;
    u32 m_unk4;
    Brick* m_brick;  // that the music belongs to
};

BrickPlayer::BrickPlayer(u32 set)
    : m_set(set), m_isPaused(true), m_isSuspended(false), m_isSeekPaused(false), m_isSeeking(false), m_isWaiting(false)
{
}

BrickPlayer::~BrickPlayer() {}

static inline s32 GetOrder(Brick::State state)
{
    switch (state)
    {
    case Brick::State_Closing:
        return 7;
    case Brick::State_Resetting:
        return 6;
    case Brick::State_Ready:
        return 5;
    case Brick::State_Opening:
        return 4;
    case Brick::State_Playing:
        return 3;
    case Brick::State_Closed:
        return 2;
    case Brick::State_Seeking:
        return 1;
    }
    return 0;
}

// The order in which the bricks are updated
bbool IsBrickBefore(const Brick* a, const Brick* b)
{
    if (a->GetState() != b->GetState())
    {
        s32 orderA = GetOrder(a->GetState());
        s32 orderB = GetOrder(b->GetState());
        return orderA > orderB;
    }
    return a->GetRange().m_tapeStart.GetValue() < b->GetRange().m_tapeStart.GetValue();
}

static inline void SortBricks(Vector<Brick*>& bricks) { Sort(bricks.begin(), bricks.end(), IsBrickBefore); }

void BrickPlayer::Update()
{
    if (!GetSound() || !GetSound()->m_trackPlayers)
        return;

    const MusicPosition& position = GetSound()->m_trackPlayers->GetPosition(m_set);
    const Brick* playing = position.m_brick;
    if (playing && playing->IsEnabled())
    {
        const PlayRange& range = playing->GetRange();
        m_time.m_musicStart = TapeBeat(range.m_tapeStart.GetValue() - range.m_start);
        m_time.m_beat = position.m_beat;
    }

    SortBricks(m_bricks);
    for (u32 i = 0; i < m_bricks.size();)
    {
        m_bricks[i]->Update(m_time);
        Brick* brick = m_bricks[i];
        if (brick->WasPlayed() && brick->IsEnabled() && brick->GetRange().m_once)
            brick->Disable();
        if (m_bricks[i]->IsDone())
        {
            delete m_bricks[i];
            m_bricks[i] = NULL;
            m_bricks[i] = m_bricks[m_bricks.size() - 1];
            m_bricks.pop_back();
        }
        else
            ++i;
    }

    if (IsReady())
    {
        if (m_isSeeking)
        {
            m_time = m_seekTime;
            m_isSeeking = false;
            m_isWaiting = true;
            for (u32 i = 0; i < m_bricks.size(); ++i)
                m_bricks[i]->Seek(m_time);
            GetSound()->m_trackPlayers->Seek(m_set, m_seekTime.m_beat);
        }
        else if (m_isWaiting && GetSound()->m_trackPlayers->IsSetPlaying(m_set))
        {
            SetPaused(m_isPaused, m_isSuspended, false);
            m_isWaiting = false;
        }
    }
    if (!GetSound()->m_trackPlayers->IsSetPlaying(m_set) && !m_isPaused && !m_isSuspended && !m_isSeekPaused)
        m_isPaused = true;
}

void BrickPlayer::RemovePlayables(const Vector<Playable*>& playables)
{
    Vector<Playable*> left = playables;
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        for (u32 j = 0; j < left.size(); ++j)
        {
            if (left[j] == m_bricks[i]->GetPlayable())
            {
                m_bricks[i]->Disable();
                m_bricks[i]->Update(m_time);
                left[j] = left[left.size() - 1];
                left.pop_back();
            }
        }
    }
}

bbool BrickPlayer::IsReady()
{
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        if (!m_bricks[i]->IsReady(m_time))
            return 0;
    }
    return 1;
}

void BrickPlayer::Start() { SetPaused(false, m_isSuspended, m_isSeekPaused); }

void BrickPlayer::Pause() { SetPaused(true, m_isSuspended, m_isSeekPaused); }

bbool BrickPlayer::IsStarted() const { return !m_isPaused; }

void BrickPlayer::Reset()
{
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        Brick* brick = m_bricks[i];
        if (brick->GetRange().m_once == true && brick->IsEnabled())
            brick->Disable();
    }
    m_time = TapeTime();
}

const TapeTime& BrickPlayer::GetTime() const { return m_isSeeking ? m_seekTime : m_time; }

void BrickPlayer::Resume() { SetPaused(m_isPaused, false, m_isSeekPaused); }

void BrickPlayer::Suspend() { SetPaused(m_isPaused, true, m_isSeekPaused); }

void BrickPlayer::Seek(Beat beat)
{
    s32 start = 0x7FFFFFFF;
    s32 end = 0;
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        const Brick* brick = m_bricks[i];
        if (start > brick->GetRange().m_start)
            start = brick->GetRange().m_start;
        if (end < brick->GetRange().GetLast())
            end = brick->GetRange().GetLast();
    }
    f32 x = beat.GetValue();
    if (Beat(x) < Beat(start))
        x = start;
    if (Beat(x) > Beat(end))
        x = end;
    SetPaused(m_isPaused, m_isSuspended, true);
    m_seekTime.m_musicStart = m_time.m_musicStart;
    m_seekTime.m_beat = x;
    m_isSeeking = true;
}

bbool BrickPlayer::IsPlaying(SceneId scene, bbool all)
{
    bbool result = 0;
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        if (m_bricks[i]->IsPlaying(scene))
        {
            if (all)
                result = 1;
            else
                return 1;
        }
    }
    return result;
}

void BrickPlayer::Stop(SceneId scene)
{
    for (u32 i = 0; i < m_bricks.size(); ++i)
    {
        if (m_bricks[i]->IsPlaying(scene))
            m_bricks[i]->Disable();
    }
}

void BrickPlayer::SetPaused(bool isPaused, bool isSuspended, bool isSeekPaused)
{
    bool wasPlaying = !m_isPaused && !m_isSuspended && !m_isSeekPaused;
    bool isPlaying = !isPaused && !isSuspended && !isSeekPaused;
    if (isPlaying != wasPlaying)
    {
        MusicTrackPlayers* players = GetSound()->m_trackPlayers;
        if (players)
        {
            if (isPlaying)
                players->StartSet(m_set);
            else
                players->PauseSet(m_set);
        }
    }
    m_isPaused = isPaused;
    m_isSuspended = isSuspended;
    m_isSeekPaused = isSeekPaused;
}

bbool BrickPlayer::HasBricks() const { return m_bricks.size() != 0; }

}  // namespace engine

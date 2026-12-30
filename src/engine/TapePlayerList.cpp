#include "Tape.h"

namespace engine {

void TapePlayerList::Start(bbool unk)
{
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Start(unk);
}

void TapePlayerList::Stop()
{
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Stop();
}

void TapePlayerList::Update(f64 ticks)
{
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        TapePlayer* player = *i;
        if (!player->IsStopped())
            player->Update(ticks);
    }
}

void TapePlayerList::Add(TapePlayer* player) { m_players.push_back(player); }

void TapePlayerList::Remove(TapePlayer* player) { m_players.Remove(player); }

void TapePlayerList::SetTime(s32 ticks)
{
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->SetTime(ticks);
}

bbool TapePlayerList::IsReady(TapeBeat start, TapeBeat length)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if (!(*i)->IsReady(startTicks, lengthTicks))
            return 0;
    }
    return 1;
}

bbool TapePlayerList::IsClosed(TapeBeat start, TapeBeat length)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if (!(*i)->IsClosed(startTicks, lengthTicks))
            return 0;
    }
    return 1;
}

bbool TapePlayerList::IsReset(TapeBeat start, TapeBeat length)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if (!(*i)->IsReset(startTicks, lengthTicks))
            return 0;
    }
    return 1;
}

void TapePlayerList::Prepare(const TapeBeat& tapeStart, const TapeBeat& start)
{
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Prepare(tapeStart, start);
}

void TapePlayerList::Close(TapeBeat start, TapeBeat length)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Close(startTicks, lengthTicks);
}

void TapePlayerList::Reset(TapeBeat start, TapeBeat length)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Reset(startTicks, lengthTicks);
}

void TapePlayerList::Open(TapeBeat start, TapeBeat length, u32 set)
{
    f32 startTicks = c_ticksPerBeat * start.GetValue();
    f32 lengthTicks = c_ticksPerBeat * length.GetValue();
    for (Vector<TapePlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Open(startTicks, lengthTicks, set);
}

}  // namespace engine

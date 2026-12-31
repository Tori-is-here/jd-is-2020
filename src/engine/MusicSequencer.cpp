#include "MusicSequencer.h"
#include "MusicTrackPlayer.h"

namespace engine {

MusicSequencer::MusicSequencer() : m_commands(c_maxEntries), m_time(16, 0), m_count(0), m_isPaused(1), m_pauseMask(0), m_isRunning(0)
{
    m_entries.Reserve(c_maxEntries);
    for (u32 i = 0; i < c_maxEntries; ++i)
        m_entries.push_back(Entry());
}

MusicSequencer::~MusicSequencer() {}

void MusicSequencer::AddTrack(MusicTrackPlayer* track, u64 time)
{
    track->Synchronize(reinterpret_cast<s32>(this));
    Command command;
    command.m_type = Command::Type_AddTrack;
    command.m_track = track;
    command.m_time = time;
    m_commands.Add(command);
}

void MusicSequencer::AddSound(BaseSoundInstance* sound, u64 time)
{
    sound->Synchronize(reinterpret_cast<s32>(this));
    Command command;
    command.m_type = Command::Type_AddSound;
    command.m_sound = sound;
    command.m_time = time;
    m_commands.Add(command);
}

void MusicSequencer::RemoveTrack(MusicTrackPlayer* track)
{
    Command command;
    command.m_type = Command::Type_RemoveTrack;
    command.m_track = track;
    m_commands.Add(command);
}

void MusicSequencer::RemoveSound(BaseSoundInstance* sound)
{
    Command command;
    command.m_type = Command::Type_RemoveSound;
    command.m_sound = sound;
    m_commands.Add(command);
}

void MusicSequencer::Start(u64 time)
{
    m_isPaused = 1;
    m_pauseMask = 0;
    Command command;
    command.m_type = Command::Type_Start;
    command.m_time = time;
    m_commands.Add(command);
}

void MusicSequencer::Pause(f32 time, u32 mask)
{
    m_pauseMask |= mask;
    if (m_pauseMask && !m_isPaused)
    {
        Command command;
        command.m_type = Command::Type_Pause;
        m_commands.Add(command);
        m_isPaused = 1;
    }
}

void MusicSequencer::Resume(f32 time, u32 mask)
{
    m_pauseMask &= mask ^ 0xFFFFFFFF;
    if (!m_pauseMask && m_isPaused)
    {
        Command command;
        command.m_type = Command::Type_Resume;
        m_commands.Add(command);
        m_isPaused = 0;
    }
}

bbool MusicSequencer::IsRunning() const { return !m_isPaused; }

void MusicSequencer::Process()
{
    for (Command* command = m_commands.Take(); command; command = m_commands.Take())
    {
        switch (command->m_type)
        {
        case Command::Type_Start:
            ProcessStart(command->m_time);
            break;
        case Command::Type_Pause:
            ProcessPause();
            break;
        case Command::Type_Resume:
            ProcessResume();
            break;
        case Command::Type_AddTrack:
            ProcessAddTrack(command->m_track, command->m_time);
            break;
        case Command::Type_AddSound:
            ProcessAddSound(command->m_sound, command->m_time);
            break;
        case Command::Type_RemoveTrack:
            ProcessRemoveTrack(command->m_track);
            break;
        case Command::Type_RemoveSound:
            ProcessRemoveSound(command->m_sound);
            break;
        case Command::Type_None:
            break;
        }
    }
    if (m_isRunning)
    {
        u64 time = m_time.Get();
        bbool isMoving = 1;
        if (isMoving)
        {
            time += 144;  // 3 ms
            m_time.Set(time);
        }
        for (u32 i = 0; i < m_count; ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.m_state == Entry::State_Waiting && s64(entry.m_time) <= s64(time))
                entry.Start();
            if (entry.m_track && isMoving)
                entry.m_track->SetPosition(time);
        }
    }
}

void MusicSequencer::ProcessAddTrack(MusicTrackPlayer* track, u64 time)
{
    for (u32 i = 0; i < c_maxEntries; ++i)
    {
        if ((*(m_entries.begin() + i)).IsFree())
        {
            track->SetInSequencer(1);
            m_entries[i].m_track = track;
            m_entries[i].m_time = time;
            ++m_count;
            return;
        }
    }
}

void MusicSequencer::ProcessAddSound(BaseSoundInstance* sound, u64 time)
{
    for (u32 i = 0; i < c_maxEntries; ++i)
    {
        if (m_entries[i].IsFree())
        {
            m_entries[i].m_sound = sound;
            m_entries[i].m_time = time;
            ++m_count;
            return;
        }
    }
}

inline void MusicSequencer::RemoveEntry(u32 i)
{
    if (m_count > 1 && i < m_count - 1)
    {
        m_entries[i] = m_entries[m_count - 1];
        m_entries[m_count - 1].Clear();
    }
    else
        m_entries[i].Clear();
    --m_count;
}

void MusicSequencer::ProcessRemoveTrack(MusicTrackPlayer* track)
{
    u32 i = 0;
    for (; i < m_count; ++i)
    {
        if (m_entries[i].m_track == track)
            break;
    }
    if (i < m_count)
    {
        track->SetInSequencer(0);
        RemoveEntry(i);
    }
}

void MusicSequencer::ProcessRemoveSound(BaseSoundInstance* sound)
{
    u32 i = 0;
    for (; i < m_count; ++i)
    {
        if (m_entries[i].m_sound == sound)
            break;
    }
    if (i < m_count)
        RemoveEntry(i);
}

void MusicSequencer::ProcessPause()
{
    for (u32 i = 0; i < m_count; ++i)
        m_entries[i].Pause();
    m_isRunning = 0;
}

void MusicSequencer::ProcessResume()
{
    u64 time = m_time.Get();
    for (u32 i = 0; i < m_count; ++i)
    {
        if (s64(m_entries[i].m_time) <= s64(time))
            m_entries[i].Start();
    }
    m_isRunning = 1;
}

void MusicSequencer::ProcessStart(u64 time)
{
    while (m_count)
    {
        if (m_entries[0].m_track)
            ProcessRemoveTrack(m_entries[0].m_track);
        if (m_entries[0].m_sound)
            ProcessRemoveSound(m_entries[0].m_sound);
    }
    m_isRunning = 0;
    m_time.Set(time);
}

void MusicSequencer::Entry::Pause()
{
    if (m_state == State_Playing)
    {
        if (m_track)
            m_track->PauseVoice();
        else
            m_sound->Unk34B358();
        m_state = State_Paused;
    }
}

void MusicSequencer::Entry::Start()
{
    if (m_state == State_Waiting)
    {
        if (m_track)
        {
            m_track->Start();
            m_track->StopSynchronizing();
        }
        else
        {
            m_sound->StartVoice();
            m_sound->StopSynchronizing();
            m_sound->Unk5C();
        }
        m_state = State_Playing;
    }
    else if (m_state == State_Paused)
    {
        if (m_track)
            m_track->ResumeVoice();
        else
            m_sound->Unk34B3BC();
        m_state = State_Playing;
    }
}

}  // namespace engine

#include "SoundSetClip.h"

#include <float.h>

#include "Actor.h"
#include "Engine.h"
#include "MusicTrackPlayers.h"
#include "SoundComponent.h"
#include "SpawnInfo.h"
#include "Tape.h"
#include "WorldManager.h"

namespace engine {

static inline Beat ToBeat(TapeBeat x) { return Beat(x.GetValue()); }

static inline bbool IsWithoutMusic(Tape::Type type) { return type != Tape::Type_Unk0 && type != Tape::Type_Unk1; }

u32 SoundSetClipPlayer::GetClipId() const { return SoundSetClip::c_id; }

SoundSetClipPlayer::SoundSetClipPlayer(Clip* clip)
    : ClipPlayer(clip), m_sound(SoundHandle::c_none), m_scene(NULL), m_resources(NULL), m_channels(NULL), m_isAdded(0), m_set(0), m_tapeStart(0), m_start(0), m_state(State_None)
{
}

void SoundSetClipPlayer::Prepare() { CreateActor(); }

void SoundSetClipPlayer::Release() { RemoveActor(); }

void SoundSetClipPlayer::Start() { PlayWithoutMusic(); }

void SoundSetClipPlayer::Stop()
{
    if (static_cast<SoundSetClip*>(m_clip)->StopsAtEnd())
        StopSound();
}

void SoundSetClipPlayer::OnStop()
{
    if (static_cast<SoundSetClip*>(m_clip)->StopsAtEnd())
        StopSound();
}

void SoundSetClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    StopSound();
    m_state = State_None;
    Prepare(TapeBeat(m_tapeStart), TapeBeat(m_start));
}

void SoundSetClipPlayer::PlayWithoutMusic()
{
    if (m_state == State_WithoutMusic)
        Play();
}

void SoundSetClipPlayer::Play()
{
    SoundComponent* sound = GetSound();
    if (!sound)
        return;
    SoundSetClip* clip = static_cast<SoundSetClip*>(m_clip);
    SoundChannel channel = clip->GetChannel();
    if (m_channels)
        channel = m_channels->Get(channel);
    u32 flag = GetChannelFlag(channel, sound, clip->GetPath().ToString().CStr());
    if (channel != SoundChannel_None)
        m_sound = sound->Play(flag, NULL);
}

void SoundSetClipPlayer::Play(f32 offset)
{
    SoundComponent* sound = GetSound();
    if (!sound)
        return;
    SoundSetClip* clip = static_cast<SoundSetClip*>(m_clip);
    SoundChannel channel = clip->GetChannel();
    if (m_channels)
        channel = m_channels->Get(channel);
    u32 flag = GetChannelFlag(channel, sound, clip->GetPath().ToString().CStr());
    if (channel != SoundChannel_None)
    {
        SoundStart start;
        start.m_set = m_set;
        start.m_beat = m_startBeat;
        start.m_offset = offset;
        m_sound = sound->Play(flag, &start);
    }
}

void SoundSetClipPlayer::StopSound()
{
    SoundComponent* sound = GetSound();
    if (sound)
        sound->Stop(m_sound, 0);
    if (m_isAdded)
        engine::GetSound()->m_trackPlayers->Remove(m_set, this);
    m_isAdded = 0;
}

void SoundSetClipPlayer::CreateActor()
{
    SoundSetClip* clip = static_cast<SoundSetClip*>(m_clip);
    SpawnInfoReference reference = SpawnInfoReference::Create();
    SpawnInfo* info = reference.Get();
    info->m_path = clip->GetPath();
    info->m_isLoaded = 1;
    info->m_resources = m_resources;
    Actor* actor = GetWorldManager()->Spawn(reference);
    if (actor)
    {
        actor->SetSaved(0);
        m_actor = actor->GetHandle();
    }
}

void SoundSetClipPlayer::RemoveActor()
{
    if (GetActor())
    {
        StopSound();
        GetActor()->Remove();
    }
    m_actor = ObjectReference();
}

SoundComponent* SoundSetClipPlayer::GetSound() const
{
    Actor* actor = GetActor();
    if (!actor)
        return NULL;
    if (actor->IsStarted())
    {
        if (!actor->GetUnk8_6())
            actor->Unk318550();
        actor->Unk318610();
    }
    if (actor->IsLoaded())
        return actor->GetComponent<SoundComponent>();
    return NULL;
}

bbool SoundSetClipPlayer::IsReady(f64 start, f64 length)
{
    if (!m_clip->IsEnabled())
        return 1;
    if (m_state == State_None)
        return 0;
    if (m_state != State_WithoutMusic && !m_isAdded)
        return 0;
    return IsLoaded();
}

void SoundSetClipPlayer::Prepare(const TapeBeat& tapeStart, const TapeBeat& start)
{
    if (!m_clip->IsEnabled())
        return;
    if (IsReady(-FLT_MAX, FLT_MAX))
        return;
    m_tapeStart = tapeStart;
    m_start = start;
    TapePlayer* player = m_player;
    while (player->GetParent())
        player = player->GetParent();
    if (IsWithoutMusic(player->GetTape()->GetType()))
    {
        m_state = State_WithoutMusic;
        return;
    }
    if (!IsLoaded())
        return;
    if (m_isAdded)
        return;
    u32 set = m_set;
    m_startBeat = Beat(m_clip->GetStart() / 24.0);
    m_endBeat = Beat(m_clip->GetEnd() / 24.0);
    for (ClipPlayer* parent = m_player->GetParentClip(); parent; parent = parent->GetPlayer()->GetParentClip())
    {
        s32 parentStart = parent->GetClip()->GetStart();
        m_startBeat = m_startBeat + parentStart / c_ticksPerBeat;
        m_endBeat = m_endBeat + parentStart / c_ticksPerBeat;
    }
    TapeBeat offset = m_tapeStart - m_start;
    m_startBeat = m_startBeat + ToBeat(offset);
    m_endBeat = m_endBeat + ToBeat(offset);
    engine::GetSound()->m_trackPlayers->Add(set, this);
    m_isAdded = 1;
    m_state = State_Waiting;
}

void SoundSetClipPlayer::Close(f64 start, f64 length) { StopSound(); }

bbool SoundSetClipPlayer::IsClosed(f64 start, f64 length)
{
    SoundComponent* sound = GetSound();
    if (sound && sound->Unk3C())
        return 0;
    return 1;
}

void SoundSetClipPlayer::Update(MusicSetPlayer* player, const Beat& beat)
{
    if (!m_clip->IsEnabled())
        return;
    Beat end = m_endBeat;
    if (beat >= end)
    {
        m_state = State_Done;
        if (m_sound.IsValid())
            StopSound();
    }
    else if (m_state != State_Started && m_state != State_Done && beat >= m_startBeat - 1.0f)
    {
        f32 offset = 0.0f;
        if (beat - m_startBeat > 0.0f)
            offset = player->GetTime(beat) - player->GetTime(m_startBeat);
        Play(offset);
        m_state = State_Started;
    }
    else if (m_state == State_None)
        m_state = State_Waiting;
}

void SoundSetClipPlayer::Cancel()
{
    SoundComponent* sound = GetSound();
    if (sound)
        sound->Stop(m_sound, 0);
    m_state = State_None;
}

bbool SoundSetClipPlayer::IsLoaded() const
{
    if (GetSound())
        return 1;
    Actor* actor = GetActor();
    return actor ? actor->IsLoaded() : 0;
}

void SoundSetClipPlayer::Open(f64 start, f64 length, u32 set)
{
    m_state = State_None;
    m_set = set;
}

bbool SoundSetClipPlayer::IsPlaying() const
{
    SoundComponent* sound = GetSound();
    bbool isPlaying = sound && sound->IsPlaying(GetHandle());
    return isPlaying;
}

}  // namespace engine

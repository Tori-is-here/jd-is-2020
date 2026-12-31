#include "TapePlayable.h"

#include "Actor.h"
#include "Scene.h"
#include "World.h"

namespace engine {

TapePlayable::TapePlayable() : m_scene(Handle()), m_isPreparing(false)
{
    m_mode = Mode_None;
    m_isStarted = false;
    m_isSeeking = false;
    m_set = 1;
    m_kind = StringId::s_invalid;
    TapeObjects::Get().Add(this);
}

TapePlayable::~TapePlayable()
{
    TapeObjects::Get().Remove(this);
    if (m_scene.Get() && m_mode != Mode_Own)
        TapeRegistry::Get().RemoveListener(m_scene, this);
}

void TapePlayable::CreatePlayers(ObjectReference scene, const StringId& label, u32 kind, const PlayRange& range)
{
    m_mode = Mode_Own;
    m_label = label;
    m_scene = scene;
    m_kind = kind;
    Vector<TapePlayer*> players;
    TapeRegistry::Get().GetPlayers(scene, players, label);
    for (u32 i = 0; i < players.size(); ++i)
    {
        TapePlayer* source = players[i];
        f32 end = c_ticksPerBeat * (range.m_start + range.m_length);
        f32 start = c_ticksPerBeat * range.m_start;
        TapePlayer* player = source->GetTape()->CreatePlayer(source->GetProviders(), kind,
                                                             start, end);
        player->SetActor(ObjectReference(players[i]->GetActor()));
        player->SetUnk30(static_cast<Scene*>(players[i]->GetScene().Get()));
        player->SetResources(players[i]->GetResources());
        player->Load();
        player->Prepare();
        player->SetTape();
        m_players.Add(player);
    }
}

void TapePlayable::SetPlayers(ObjectReference scene, const StringId& label, bool isSeeking)
{
    m_mode = Mode_Label;
    m_isSeeking = isSeeking;
    m_label = label;
    m_scene = scene;
    TapeRegistry::Get().AddListener(m_scene, this);
    Vector<TapePlayer*> players;
    TapeRegistry::Get().GetPlayers(scene, players, label);
    for (u32 i = 0; i < players.size(); ++i)
        m_players.Add(players[i]);
}

void TapePlayable::SetPlayer(TapePlayer* player)
{
    m_mode = Mode_One;
    m_players.Add(player);
    m_scene = player->GetScene();
    BaseObject* object = static_cast<BaseObject*>(player->GetActor().Get());
    if (object)
    {
        Actor* actor = DynamicCast<Actor>(object, Actor::c_id);
        if (actor)
            m_scene = actor->GetWorld()->GetFirstScene()->GetHandle();
    }
    if (m_scene.Get())
        TapeRegistry::Get().AddListener(m_scene, this);
}

void TapePlayable::Open(const PlayRange& range, u32 set, Brick* brick)
{
    m_set = set;
    m_range = range;
    m_players.Open(range.m_start, range.m_length, set);
    m_isPreparing = true;
}

void TapePlayable::Seek(Beat beat)
{
    s32 ticks = GetTicks(beat.GetValue());
    m_players.SetTime(ticks);
}

bbool TapePlayable::IsReady() { return m_players.IsReady(m_range.m_start, m_range.m_length) == 1; }

void TapePlayable::Close() { m_players.Close(m_range.m_start, m_range.m_length); }

void TapePlayable::Reset() { m_players.Reset(m_range.m_start, m_range.m_length); }

bbool TapePlayable::IsClosed()
{
    bbool isClosed = m_players.IsClosed(m_range.m_start, m_range.m_length) == 1;
    if (isClosed)
        DestroyPlayers();
    return isClosed;
}

bbool TapePlayable::IsReset()
{
    bbool isReset = m_players.IsReset(m_range.m_start, m_range.m_length) == 1;
    if (isReset)
        DestroyPlayers();
    return isReset;
}

void TapePlayable::Start()
{
    PreparePlayers();
    m_players.Start(0);
    m_isStarted = true;
    if (m_isSeeking)
    {
        m_players.SetTime(c_ticksPerBeat * m_range.m_start);
        m_isSeeking = false;
    }
}

void TapePlayable::Stop()
{
    m_players.Stop();
    m_isStarted = true;
}

void TapePlayable::Update(Beat beat)
{
    if (m_isPreparing)
    {
        m_players.Prepare(TapeBeat(m_range.m_tapeStart), TapeBeat(m_range.m_start));
        if (m_players.IsReady(m_range.m_start, m_range.m_length))
            m_isPreparing = false;
    }
    if (m_isStarted)
        m_players.Update(GetTicks(beat.GetValue()));
}

void TapePlayable::OnTapeAdded(TapePlayer* player)
{
    if (m_label == StringId::s_invalid)
        m_players.Add(player);
    else
    {
        Vector<TapePlayer*> players;
        TapeRegistry::Get().GetPlayers(m_scene, players, m_label);
        for (u32 i = 0; i < players.size(); ++i)
        {
            if (players[i] == player)
                m_players.Add(player);
        }
    }
}

void TapePlayable::OnTapeRemoved(TapePlayer* player) { m_players.Remove(player); }

String8 TapePlayable::GetName() { return "Tape"; }

String8 TapePlayable::GetDescription(const PlayRange& range)
{
    if (m_mode == Mode_None)
        return "Warning: Uninitialized!";

    String8 sceneName = "";
    Scene* scene = static_cast<Scene*>(m_scene.Get());
    if (scene)
        sceneName = scene->GetName();
    String8 playing = "";
    String8 stopped = "";
    u32 missingCount = 0;
    Vector<TapePlayer*> players;
    m_players.GetPlayers(players);
    for (u32 i = 0; i < players.size(); ++i)
    {
        TapePlayer* player = players[i];
        if (player)
        {
            if (player->IsPlaying())
            {
                playing += player->GetTape()->GetPath().GetNameWithoutExtension();
                playing += ";";
            }
            else
            {
                stopped += player->GetTape()->GetPath().GetNameWithoutExtension();
                stopped += ";";
            }
        }
        else
            ++missingCount;
    }
    if (playing.GetLength())
        playing.Truncate(playing.GetLength() - 1);
    if (stopped.GetLength())
        stopped.Truncate(stopped.GetLength() - 1);

    String8 text;
    if (m_mode != Mode_Own)
    {
        const char* warning = missingCount ? "(Some TapePlayers are NULL!)" : "";
        text.SetFormat("[%s][%s] Playing: %s | Stopped: %s %s", sceneName.CStr(), m_label.GetText(), playing.CStr(),
                       stopped.CStr(), warning);
    }
    else
    {
        u32 clipCount = 0;
        Vector<TapePlayer*> ownPlayers;
        m_players.GetPlayers(ownPlayers);
        for (u32 i = 0; i < ownPlayers.size(); ++i)
            clipCount += ownPlayers[i]->GetClipCount();
        StringId kind = m_kind;
        s32 start = m_range.m_start;
        s32 length = m_range.m_length;
        const char* kindName = kind == StringId::s_invalid ? "ALL CLIPS" : kind.GetText();
        text.SetFormat("%s<%d-%d>(=%d clips) [%s][%s]", kindName, start, start + length, clipCount, sceneName.CStr(),
                       m_label.GetText());
    }
    return text;
}

void TapePlayable::PreparePlayers()
{
    TapeBeat start = m_range.m_start;
    TapeBeat tapeStart = m_range.m_tapeStart;
    Vector<TapePlayer*> players;
    m_players.GetPlayers(players);
    for (u32 i = 0; i < players.size(); ++i)
    {
        TapePlayer* player = players[i];
        player->SetTape();
        player->SetStart(tapeStart, start);
    }
}

void TapePlayable::DestroyPlayers()
{
    if (m_mode == Mode_Own)
    {
        Vector<TapePlayer*> players;
        m_players.GetPlayers(players);
        for (s32 i = players.size() - 1; i >= 0; --i)
        {
            TapePlayer* player = players[i];
            player->GetTape()->DestroyPlayer(player);
        }
        m_players.Clear();
    }
}

}  // namespace engine

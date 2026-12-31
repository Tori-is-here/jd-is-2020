#include "TapeCaseComponent.h"
#include <float.h>

#include "Actor.h"
#include "ActorProviders.h"
#include "Engine.h"
#include "MusicTrackPlayers.h"
#include "MusicPosition.h"
#include "MusicTrackData.h"
#include "Scene.h"
#include "Serializer.h"
#include "World.h"

namespace engine {

void TapeCase_Component::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 8);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeCase_Component::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.BeginCondition(flags, Serializer::Condition_Data);
    serializer.EndCondition();
}

void TapeCase_Component::Load(u32 mode)
{
    SceneActorProvider* provider = new (MemoryId_Sequence) SceneActorProvider;
    provider->SetActor(m_actor->GetHandle());
    m_providers[StringId::s_invalid] = provider;
    m_ownsProvider = 1;

    Vector<TapeCaseEntry*> entries;
    GetEntries(entries);
    for (u32 i = 0; i < entries.size(); ++i)
        AddTape(*entries[i]);
}

void TapeCase_Component::Start()
{
    m_scene = m_actor->GetWorld()->GetFirstScene()->GetHandle();
    Vector<TapeCaseEntry*> entries;
    GetEntries(entries);
    const Vector<TapeCaseEntry*>& all = entries;
    for (u32 i = 0; i < all.size(); ++i)
    {
        Prepare(all[i]->m_label);
        TapePlayer* player = GetPlayer(all[i]->m_label);
        if (player)
        {
            TapeRegistry::Get().AddPlayer(player->GetTape()->GetType(), m_scene, player, all[i]->m_label);
            player->SetTape();
        }
    }
    TapeRegistry::Get().AddCase(this);
}

void TapeCase_Component::Stop()
{
    s32 index = TapeRegistry::Get().FindCase(this);
    if (index >= 0)
        TapeRegistry::Get().GetCases().EraseFast(index);
    for (u32 i = 0; i < m_players.size(); ++i)
    {
        TapePlayer* player = m_players[i].m_player;
        TapeRegistry::Get().RemovePlayer(player->GetTape()->GetType(), m_scene, player);
        player->Release();
    }
}

void TapeCase_Component::Unk64()
{
    if (IsReady("AUTOPLAY") && !IsPlaying("AUTOPLAY"))
        Play("AUTOPLAY");
}

void TapeCase_Component::Unk68() { Stop("AUTOPLAY"); }

void TapeCase_Component::Unload()
{
    for (u32 i = 0; i < m_players.size(); ++i)
    {
        Entry& x = m_players[i];
        x.m_player->RemoveListener(this);
        x.m_player->Unload();
        x.m_player->GetTape()->DestroyPlayer(x.m_player);
    }
    m_players.clear();

    Vector<TapeCaseEntry*> entries;
    GetEntries(entries);
    for (u32 i = 0; i < entries.size(); ++i)
        g_engine.m_resources->ReleaseTemplate(entries[i]->m_path, ObjectReference(m_actor->GetHandle()));

    if (m_ownsProvider)
    {
        ActorProviders::Iterator i = m_providers.Find(reinterpret_cast<const u32&>(StringId::c_invalid));
        if (i != m_providers.GetEnd())
        {
            delete i->m_second;
            i->m_second = NULL;
        }
    }
    m_providers.clear();
}

void TapeCase_Component::SetProvider(const u32 id, ActorProvider* provider)
{
    if (id == StringId::s_invalid && m_ownsProvider && m_providers[id])
    {
        delete m_providers[id];
        m_providers[id] = NULL;
        m_ownsProvider = 0;
    }
    m_providers[id] = provider;
    for (Entries::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if (i->m_player)
            i->m_player->SetProvider(id, provider);
    }
}

bbool TapeCase_Component::AddTape(TapeCaseEntry& entry)
{
    FoundEntry position = Find(entry.m_label);
    if (position.m_isFound)
        return 0;
    Tape* tape = g_engine.m_resources->GetTemplate<Tape>(entry.m_path, ObjectReference(m_actor->GetHandle()));
    if (tape)
    {
        TapePlayer* player = tape->CreatePlayer(m_providers, StringId::s_invalid, -0x7FFFFFFF, 0x7FFFFFFF);
        ObjectReference actor;
        actor = m_actor->GetHandle();
        player->SetActor(actor);
        player->SetUnk30(m_actor->GetScene());
        player->SetResources(m_actor->GetResources());
        player->Load();
        m_players.insert(position.m_entry, Entry(entry.m_label, player));
        player->AddListener(this);
        return 1;
    }
    return 0;
}

bbool TapeCase_Component::Prepare(const StringId& label)
{
    FoundEntry position = Find(label);
    if (position.m_isFound && position.m_entry->m_player)
    {
        position.m_entry->m_player->Prepare();
        return 1;
    }
    return 0;
}

void TapeCase_Component::GetEntries(Vector<TapeCaseEntry*>& entries) const { GetTemplate()->GetEntries(entries); }

const TapeCase_Template* TapeCase_Component::GetTemplate() const { return reinterpret_cast<const TapeCase_Template*>(m_template); }

Tape* TapeCase_Component::GetTape(const StringId& label) const
{
    FoundEntry position = Find(label);
    return position.m_isFound ? position.m_entry->m_player->GetTape() : NULL;
}

TapePlayer* TapeCase_Component::GetPlayer(const StringId& label) const
{
    FoundEntry position = Find(label);
    return position.m_isFound ? position.m_entry->m_player : NULL;
}

TapePlayer* TapeCase_Component::GetPlayer(const Tape* tape)
{
    for (Entries::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if (i->GetTape() == tape)
            return i->m_player;
    }
    return NULL;
}

bbool TapeCase_Component::Play(const StringId& label, u32 set) { return PlayTape(GetPlayer(label), set); }

bbool TapeCase_Component::Play(const StringId& label)
{
    TapePlayer* player = GetPlayer(label);
    if (!player)
        return 0;
    switch (player->GetTape()->GetType())
    {
    case Tape::Type_Unk0:
        Play(label, 1);
        break;
    case Tape::Type_Unk1:
        Play(label, 0);
        break;
    }
    if (player->GetTape()->GetType() == Tape::Type_Unk3)
        m_position = 0.0f;
    StopGroup(label, 1);
    player->SetLabel(label);
    player->Resume();
    return 1;
}

void TapeCase_Component::StopAll()
{
    for (Entries::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        i->m_player->Stop();
}

void TapeCase_Component::Stop(const StringId& label)
{
    TapePlayer* player = GetPlayer(label);
    if (player)
        player->Stop();
}

bbool TapeCase_Component::IsReady(const StringId& label)
{
    TapePlayer* player = GetPlayer(label);
    if (!player)
        return 0;
    return player->IsReady(-DBL_MAX, DBL_MAX);
}

bbool TapeCase_Component::IsPlaying(const StringId& label)
{
    TapePlayer* player = GetPlayer(label);
    if (!player)
        return 0;
    return player->IsPlaying();
}

bbool TapeCase_Component::IsPlaying()
{
    for (Entries::Iterator i = m_active.begin(); i != m_active.end(); ++i)
    {
        if (i->m_player->IsPlaying())
            return 1;
    }
    return 0;
}

void TapeCase_Component::AddListener(TapePlayerListener* listener)
{
    for (Entries::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        i->m_player->AddListener(listener);
}

void TapeCase_Component::RemoveListener(TapePlayerListener* listener)
{
    for (Entries::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        i->m_player->RemoveListener(listener);
}

// Where the player is
inline TapeCase_Component::Entries::Iterator TapeCase_Component::FindPlayer(Entries::Iterator first, Entries::Iterator last, TapePlayer* player)
{
    while (first != last && first->m_player != player)
        ++first;
    return first;
}

static inline const MusicPosition* GetMusicPosition(Tape::Type type)
{
    switch (type)
    {
    case Tape::Type_Unk4:
        return &GetSound()->m_trackPlayers->GetPosition(1);
    case Tape::Type_Unk5:
        return &GetSound()->m_trackPlayers->GetPosition(0);
    case Tape::Type_Unk6:
        return &GetSound()->m_trackPlayers->GetCurrentPosition();
    }
    return NULL;
}

void TapeCase_Component::Update(f64 time)
{
    m_time += time;
    for (u16 i = 0; i < m_changes.size(); ++i)
    {
        const Change& change = m_changes[i];
        if (change.m_isStopped == 1)
        {
            Entries::Iterator x = FindPlayer(m_active.begin(), m_active.end(), change.m_player);
            if (x != m_active.end())
            {
                *x = m_active.back();
                m_active.pop_back();
            }
        }
        else
        {
            TapePlayer* player = change.m_player;
            Entries::Iterator end = m_active.end();
            if (FindPlayer(m_active.begin(), end, player) == end)
            {
                Entries::Iterator last = m_players.end();
                Entries::Iterator x = FindPlayer(m_players.begin(), last, player);
                if (x != last)
                    m_active.push_back(*x);
            }
        }
    }
    m_changes.clear();

    for (s32 i = m_active.size() - 1; i >= 0; --i)
    {
        TapePlayer* player = m_active[i].m_player;
        Tape* tape = player->GetTape();
        if (player->IsStopped())
            continue;
        switch (tape->GetType())
        {
        case Tape::Type_Unk2:
            player->Update(GetTicksOfHalf(m_time));
            break;
        case Tape::Type_Unk3:
        {
            String8 name = GetFileName(tape->GetPathText());
            Map<String8, Position>::Iterator x = m_positions.Find(name);
            f64 ticks;
            if (x != m_positions.GetEnd())
                ticks = x->m_second.m_value * tape->GetLength();
            else
                ticks = m_position * tape->GetLength();
            if (0.0 == ticks)
                ticks = 0.00001;
            player->Update(ticks);
            player->ResetStartTime();
            break;
        }
        case Tape::Type_Unk4:
        case Tape::Type_Unk5:
        case Tape::Type_Unk6:
            if (m_actor->IsUnk8_8() || player->IsWaiting())
            {
                const MusicPosition* position = GetMusicPosition(tape->GetType());
                if (position)
                {
                    const MusicTrackData* data = position->m_data;
                    f64 ticks = 0.0;
                    if (data)
                    {
                        s32 beat = f32(floor(position->m_beat.GetValue()));
                        MusicBar bar = data->GetTrack().GetBar(TapeBeat(beat));
                        f64 offset = (position->m_beat - Beat(bar.m_start)).GetValue();
                        while (f32(offset) > 4.0f)
                            offset = f32(offset) - 4.0f;
                        f32 inBar = c_ticksPerBeat * f32(offset);
                        f32 start = c_ticksPerBeat * s32(bar.m_length * (bar.m_index % tape->GetBarCount()));
                        ticks = start + inBar;
                    }
                    player->Update(ticks);
                    player->ResetStartTime();
                }
            }
            break;
        }
    }
}

void TapeCase_Component::SetPosition(f32 position) { m_position = position; }

void TapeCase_Component::SetPosition(const StringId& label, f32 position)
{
    Tape* tape = GetTape(label);
    if (tape)
        SetPosition(GetFileName(tape->GetPathText()).CStr(), position);
}

void TapeCase_Component::SetPosition(const char* name, f32 position) { SetPosition(name, position, 0); }

void TapeCase_Component::SetPosition(const char* name, f32 position, s32 owner)
{
    String8 key(name);
    Map<String8, Position>::Iterator i = m_positions.InsertPair(key, Position(position, 0));
    if (owner == 0 && i->m_second.m_owner == 1)
        return;
    i->m_second.m_owner = owner;
    i->m_second.m_value = position;
}

void TapeCase_Component::ClearActors(const StringId& label)
{
    TapePlayer* player = GetPlayer(label);
    if (player)
        player->ClearActors();
}

String8 TapeCase_Component::GetFileName(const String8& path) const
{
    s32 i = path.LastIndexOf('/', -1);
    if (i == -1)
        return path;
    return path.SubString(i + 1, path.GetLength() - 1);
}

void TapeCase_Component::StopGroup(const StringId& label, bbool includesLabel)
{
    Vector<TapeCaseEntry*> entries;
    GetTemplate()->GetEntries(entries);
    u32 group = -1;
    const Vector<TapeCaseEntry*>& all = entries;
    for (u32 i = 0; i < all.size(); ++i)
    {
        if (all[i]->m_label == label)
        {
            group = all[i]->m_group;
            break;
        }
    }
    for (u32 i = 0; i < entries.size(); ++i)
    {
        if (group == entries[i]->m_group && (includesLabel || !(entries[i]->m_label == label)))
            Stop(entries[i]->m_label);
    }
}

void TapeCase_Component::OnState(TapePlayer* player)
{
    m_changes.push_back(Change(player->IsStopped(), player));
}

struct IsLess {
    template <class T>
    bbool operator()(const T& a, const T& b) const { return a < b; }
};

TapeCase_Component::FoundEntry TapeCase_Component::Find(const StringId& label)
{
    FoundEntry result(LowerBound(m_players.begin(), m_players.end(), Entry(label, NULL), IsLess()), false);
    result.m_isFound = result.m_entry != m_players.end() && !(label < result.m_entry->m_label);
    return result;
}

TapeCase_Component::FoundEntry TapeCase_Component::Find(const StringId& label) const
{
    Entries& players = const_cast<Entries&>(m_players);
    FoundEntry result(LowerBound(players.begin(), players.end(), Entry(label, NULL), IsLess()), false);
    result.m_isFound = result.m_entry != players.end() && !(label < result.m_entry->m_label);
    return result;
}

}  // namespace engine

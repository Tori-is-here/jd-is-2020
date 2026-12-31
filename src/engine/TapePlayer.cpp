#include <algorithm>
#include <functional>

#include "Tape.h"

#include "ClipPlayerPool.h"
#include "Engine.h"
#include "PivotClip.h"
#include "Scene.h"
#include "Sort.h"
#include "SpawnActorClip.h"
#include "TapeReferenceClip.h"

namespace engine {

static const f64 c_first = -3.4028234663852886e38;
static const f64 c_last = 3.4028234663852886e38;

template <class T>
static inline T Clamp(T x, const T& low, const T& high)
{
    x = x > low ? x : low;
    x = x < high ? x : high;
    return x;
}

// The game casts the clip itself to the class of a player, which it never is
static inline PivotClipPlayer* GetPivotClip(Clip* clip)
{
    if (clip)
    {
        if (clip->IsClass(PivotClipPlayer::c_id))
            return reinterpret_cast<PivotClipPlayer*>(clip);
    }
    return NULL;
}

static bbool IsBefore(ClipPlayer* a, ClipPlayer* b)
{
    Clip* clipA = a->GetClip();
    Clip* clipB = b->GetClip();
    if (clipA->GetEnd() < clipB->GetEnd())
        return 1;
    if (clipA->GetEnd() > clipB->GetEnd())
        return 0;
    if (GetPivotClip(clipA))
        return 1;
    return 0;
}

static bbool IsClipBefore(const TimedClip& a, const TimedClip& b)
{
    Clip* clipA = a.m_player->GetClip();
    Clip* clipB = b.m_player->GetClip();
    s32 timeA = a.GetTime(clipA);
    s32 timeB = b.GetTime(clipB);
    if (timeA < timeB)
        return 1;
    if (timeA > timeB)
        return 0;
    if (GetPivotClip(clipA))
        return 1;
    return 0;
}

void TimedClip::Update(f64 ticks)
{
    Clip* clip = m_player->GetClip();
    if (!clip->IsEnabled())
        return;
    ticks -= m_offset;
    if (m_isReversed)
        ticks = m_length - ticks;
    if (m_start <= ticks && ticks <= m_end && ticks < clip->GetEnd())
    {
        if (!m_player->IsActive())
        {
            m_player->Start();
            m_player->SetActive(1);
        }
    }
    ticks = Clamp(ticks, f64(m_start), f64(m_end));
    ticks -= clip->GetStart();
    TapeReferenceClipPlayer* reference = DynamicCast<TapeReferenceClipPlayer>(m_player, TapeReferenceClipPlayer::c_id);
    if (reference)
    {
        if (ticks < reference->GetLength())
            reference->SetTime(ticks);
    }
    else
        m_player->Update(ticks);
}

TapePlayer::TapePlayer(Tape* tape)
    : m_hasClips(0), m_state(State_Stopped), m_isReversed(0), m_startTime(0.0), m_time(0.0), m_tape(tape), m_scene(NULL),
      m_resources(NULL), m_unk48(StringId::s_invalid), m_parent(NULL), m_tapeStart(0), m_start(0), m_set(0)
{
    if (!m_tape->GetName().IsEmpty())
        TapeObjects::Get().Add(this);
}

TapePlayer::~TapePlayer()
{
    if (!m_tape->GetName().IsEmpty())
        TapeObjects::Get().Remove(this);
}

void TapePlayer::AddClip(ClipPlayer* clip)
{
    m_clips.push_back(clip);
    clip->SetPlayer(this);
}

inline void TapePlayer::ChangeState(State state)
{
    m_state = state;
    for (u32 i = 0; i < m_listeners.size(); ++i)
        m_listeners[i]->OnState(this);
}

inline void TapePlayer::SetState(State state)
{
    if (m_state != state)
    {
        if (m_state == State_Stopped)
            CreateClips();
        ChangeState(state);
    }
}

void TapePlayer::Update(f64 ticks)
{
    Prepare(m_tapeStart, m_start);
    switch (m_state)
    {
    case State_Pausing:
        SetState(State_Paused);
        m_startTime = ticks - m_time;
        SetTime(m_time);
        break;
    case State_Resuming:
        SetState(State_Playing);
        m_startTime = ticks - m_time;
        SetTime(m_time);
        break;
    case State_Starting:
        if (IsReady(c_first, c_last))
        {
            SetState(State_Playing);
            m_startTime = ticks;
            m_time = m_tape->GetFirstStart() - 1;
        }
        break;
    case State_Stopped:
        return;
    }

    bbool isPaused = m_state == State_Paused;
    if (isPaused)
        m_startTime = ticks - m_time;
    if (m_state == State_Playing || isPaused)
    {
        f64 previous = m_time;
        m_time = ticks - m_startTime;
        for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        {
            ClipPlayer* clip = *i;
            f64 time = m_time - clip->GetClip()->GetStart();
            PlaySkippedClip(clip, previous - clip->GetClip()->GetStart(), time);
            StopClip(clip, time, 1);
            if (DynamicCast<PivotClipPlayer>(clip, PivotClipPlayer::c_id))
                PlayClip(clip, time);
            if (m_state == State_Stopped)
                break;
        }
        for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        {
            ClipPlayer* clip = *i;
            f64 time = m_time - clip->GetClip()->GetStart();
            if (!DynamicCast<PivotClipPlayer>(clip, PivotClipPlayer::c_id))
            {
                PlayClip(clip, time);
                if (m_state == State_Stopped)
                    break;
            }
        }
        bool isAtEnd;
        if (m_isReversed)
            isAtEnd = m_time < 0.0;
        else
            isAtEnd = m_time >= m_tape->GetLength();
        if (IsStoppedAtEnd() && isAtEnd)
            Stop();
    }
}

void TapePlayer::Start(bbool unk)
{
    m_startTime = unk;
    m_time = m_tape->GetFirstStart() - 1;
    SetState(State_Playing);
}

void TapePlayer::StartAt(f64 ticks)
{
    m_startTime = 0.0;
    m_time = ticks;
    SetState(State_Playing);
}

void TapePlayer::Resume()
{
    switch (m_state)
    {
    case State_Pausing:
        SetState(State_Resuming);
        break;
    case State_Paused:
        SetState(State_Playing);
        break;
    case State_Stopped:
    case State_Starting:
        SetState(State_Starting);
        break;
    }
}

void TapePlayer::Stop()
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
    {
        ClipPlayer* clip = *i;
        StopClip(clip, m_isReversed ? -3.4028235e38f : 3.4028235e38f, 0);
        clip->OnStop();
    }
    if (m_state != State_Stopped)
    {
        ChangeState(State_Stopped);
        for (u32 i = 0; i < m_listeners.size(); ++i)
            m_listeners[i]->OnStop(this);
    }
    if (m_tape->IsFreedAfterPlay())
        Release();
    DestroyClips();
}

void TapePlayer::Pause(f64 ticks)
{
    m_time = ticks;
    switch (m_state)
    {
    case State_Starting:
    case State_Playing:
        ChangeState(State_Resuming);
        break;
    case State_Pausing:
    case State_Resuming:
        break;
    case State_Stopped:
        CreateClips();
    default:
        ChangeState(State_Pausing);
        break;
    }
}

ClipPlayer* TapePlayer::GetClip(u32 i) const { return m_clips[i]; }

u32 TapePlayer::GetClipCount() const { return m_clips.size(); }

void TapePlayer::FindClips(u32 id, Vector<ClipPlayer*>& clips) const
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        if (m_clips[i]->IsClass(id))
            clips.push_back(m_clips[i]);
    }
}

ObjectReference TapePlayer::GetScene() const
{
    if (m_scene)
        return m_scene->GetHandle();
    return ObjectReference();
}

void TapePlayer::SetUnk30(Scene* scene)
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->SetScene(scene);
    m_scene = scene;
}

void TapePlayer::SetResources(Pickable::ResourceSet* x)
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->SetResources(x);
    m_resources = x;
}

void TapePlayer::SetActor(const ObjectReference& actor)
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->SetActor(actor);
    m_actor = actor;
}

void TapePlayer::SetName(const String8& name) { m_name.Set(name); }

void TapePlayer::SetParent(ClipPlayer* parent)
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->SetParent(parent);
    m_parent = parent;
}

// Finds no actors
class EmptyActorProvider : public ActorProvider {
public:
    EmptyActorProvider() : m_unk4(0) {}

    virtual ObjectReference FindActor(const ObjectPath& path);

private:
    u32 m_unk4;
};

ActorProvider* TapePlayer::GetProvider(const u32& id)
{
    ActorProviders::Iterator i = m_providers.Find(id);
    if (i != m_providers.GetEnd())
        return i->m_second;
    i = m_providers.Find(StringId::s_invalid);
    if (i != m_providers.GetEnd())
        return i->m_second;
    static EmptyActorProvider s_provider;
    return &s_provider;
}

void TapePlayer::SetProviders(const ActorProviders& providers)
{
    m_providers.clear();
    for (ActorProviders::ConstIterator i = providers.GetBegin(); i != providers.GetEnd(); ++i)
        SetProvider(i->m_first, i->m_second);
}

void TapePlayer::SetProvider(u32 id, ActorProvider* provider)
{
    u32 key = id;
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->SetProvider(id, provider);
    m_providers[key] = provider;
}

void TapePlayer::Load()
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->Load();
}

void TapePlayer::Prepare()
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->Prepare();
    SortClips();
}

void TapePlayer::Release()
{
    DestroyClips();
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->Release();
}

void TapePlayer::Unload()
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        (*i)->Unload();
}

bbool TapePlayer::PlayClip(ClipPlayer* clip, f64 ticks)
{
    if (IsInClip(ticks, clip->GetClip()))
    {
        if (!clip->IsActive())
        {
            clip->Start();
            if (m_state == State_Stopped)
                return 0;
            clip->SetActive(1);
        }
        clip->Update(ticks);
        return 1;
    }
    return 0;
}

bbool TapePlayer::PlaySkippedClip(ClipPlayer* player, f64 previous, f64 ticks)
{
    Clip* clip = player->GetClip();
    if (clip->IsEnabled())
    {
        if (!m_isReversed && previous < clip->GetLead() && ticks > clip->GetLength() + clip->GetTail())
        {
            player->Start();
            player->SetActive(1);
            player->Update(clip->GetLength());
            player->Stop();
            player->SetActive(0);
            return 1;
        }
        if (m_isReversed && previous > clip->GetLength() + clip->GetTail() && ticks < clip->GetLead())
        {
            player->Start();
            player->SetActive(1);
            player->Update(0.0);
            player->Stop();
            player->SetActive(0);
            return 1;
        }
    }
    return 0;
}

bbool TapePlayer::StopClip(ClipPlayer* player, f64 ticks, bbool isUpdated)
{
    Clip* clip = player->GetClip();
    if (player->IsActive() && !IsInClip(ticks, clip))
    {
        ticks = Clamp(ticks, 0.0, f64(clip->GetLength()));
        if (isUpdated)
            player->Update(ticks);
        player->Stop();
        player->SetActive(0);
        return 1;
    }
    return 0;
}

void TapePlayer::Refresh()
{
    SortClips();
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        ClipPlayer* clip = m_clips[i];
        ClipPlayerWithActor* actor = DynamicCast<ClipPlayerWithActor>(clip, ClipPlayerWithActor::c_id);
        if (actor)
            actor->ClearActors();
        SpawnActorClipPlayer* spawn = DynamicCast<SpawnActorClipPlayer>(clip, SpawnActorClipPlayer::c_id);
        if (spawn)
            spawn->Refresh();
        TapeReferenceClipPlayer* reference = DynamicCast<TapeReferenceClipPlayer>(clip, TapeReferenceClipPlayer::c_id);
        if (reference)
            reference->GetTapePlayer()->Refresh();
    }
}

template <class T, class C>
static inline void SortAll(T& items, C isLess)
{
    Sort(items.begin(), items.end(), isLess);
}

struct IsLessClip {
    bbool operator()(Clip* const& a, Clip* const& b) const { return a < b; }
};

void TapePlayer::Reload(const ActorProviders& providers)
{
    DestroyClips();
    Vector<Clip*> clips;
    Vector<Clip*> old;
    for (Vector<Clip*>::Iterator i = m_tape->GetClips().begin(); i != m_tape->GetClips().end(); ++i)
        clips.push_back(*i);
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
        old.push_back((*i)->GetClip());
    u32 added = 0;
    u32 removed = 0;
    IsLessClip isLess;
    SortAll(clips, isLess);
    IsLessClip isLessOld;
    SortAll(old, isLessOld);
    Vector<Clip*>::Iterator i = clips.begin();
    Vector<Clip*>::Iterator j = old.begin();
    while (i != clips.end() || j != old.end())
    {
        if (i == clips.end() || (j != old.end() && *i > *j))
        {
            for (u32 k = 0; k < m_clips.size(); ++k)
            {
                ClipPlayer* player = m_clips[k];
                if (player->GetClip() == *j)
                {
                    ++removed;
                    player->OnSeek();
                    Clip* clip = player->GetClip();
                    player->Release();
                    clip->DestroyPlayer(player);
                    m_clips.RemoveAt(k);
                    break;
                }
            }
            ++j;
        }
        else if (j == old.end() || (i != clips.end() && *i < *j))
        {
            Clip* clip = *i;
            if (!ClipPlayerPool::Get().HasClass(clip->GetPlayerId()))
            {
                ++added;
                ClipPlayer* player = clip->CreatePlayer();
                player->SetScene(m_scene);
                player->SetResources(m_resources);
                player->SetActor(m_actor);
                player->SetProviders(providers);
                player->SetPlayer(this);
                player->Load();
                player->Prepare();
                AddClip(player);
                player->SetTape(m_tape);
                player->Open(c_first, c_last, m_set);
                player->SetStart(m_tapeStart, m_start);
                player->Prepare(TapeBeat(m_tapeStart), TapeBeat(m_start));
            }
            ++i;
        }
        else
        {
            ++i;
            ++j;
        }
    }
    if (m_state != State_Stopped)
        CreateClips();
    if (removed || added)
        SetTime(m_time);
    Refresh();
    SetTape();
}

f64 TapePlayer::GetTime() const { return m_time; }

bbool TapePlayer::IsReady(f64 start, f64 length)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        if (!m_clips[i]->IsReady(start, length))
            return 0;
    }
    return 1;
}

bbool TapePlayer::IsClosed(f64 start, f64 length)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i]->GetClip();
        if (clip->GetEnd() < start || start + length < clip->GetStart())
            continue;
        if (!m_clips[i]->IsClosed(start, length))
            return 0;
    }
    return 1;
}

bbool TapePlayer::IsReset(f64 start, f64 length)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i]->GetClip();
        if (clip->GetEnd() < start || start + length < clip->GetStart())
            continue;
        if (!m_clips[i]->IsReset(start, length))
            return 0;
    }
    return 1;
}

void TapePlayer::Open(f64 start, f64 length, u32 set)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i]->GetClip();
        if (clip->GetEnd() < start || start + length < clip->GetStart())
            continue;
        m_clips[i]->Open(start - clip->GetStart(), length, set);
    }
    m_set = set;
}

void TapePlayer::Prepare(TapeBeat tapeStart, TapeBeat start)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
        m_clips[i]->Prepare(TapeBeat(tapeStart), TapeBeat(start));
}

void TapePlayer::Close(f64 start, f64 length)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i]->GetClip();
        if (clip->GetEnd() < start || start + length < clip->GetStart())
            continue;
        m_clips[i]->Close(start, length);
    }
}

void TapePlayer::Reset(f64 start, f64 length)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i]->GetClip();
        if (clip->GetEnd() < start || start + length < clip->GetStart())
            continue;
        m_clips[i]->Reset(start, length);
    }
}

bbool TapePlayer::IsWaiting() const
{
    switch (m_state)
    {
    case State_Starting:
    case State_Pausing:
    case State_Resuming:
        return 1;
    }
    return 0;
}

bbool TapePlayer::IsPlaying() const
{
    switch (m_state)
    {
    case State_Starting:
    case State_Playing:
    case State_Resuming:
        return 1;
    case State_Stopped:
    case State_Paused:
    case State_Pausing:
        return 0;
    }
    return 0;
}

void TapePlayer::OnSeek() { std::for_each(m_clips.begin(), m_clips.end(), std::mem_fun(&ClipPlayer::OnSeek)); }

void TapePlayer::SetTime(f64 ticks)
{
    Vector<TapePlayer*> players;
    GetPlayers(players);
    for (u32 i = 0; i < players.size(); ++i)
    {
        if (players[i]->IsStopped())
            players[i]->CreateClips();
    }
    OnSeek();
    Seek(ticks, 0x80000000, 0);
    m_time = ticks;
    for (u32 i = 0; i < players.size(); ++i)
    {
        if (players[i]->IsStopped())
            players[i]->DestroyClips();
    }
}

void TapePlayer::Seek(f64 ticks, s32 from, u32 flags)
{
    Vector<TimedClip> clips;
    GetClips(clips, from, s32(ticks), 0, 0, 0);
    if (flags & 1)
    {
        for (s32 i = clips.size() - 1; i >= 0; --i)
        {
            if (clips[i].m_player->IsSkipped())
                clips.RemoveAt(i);
        }
    }
    SortAll(clips, IsClipBefore);
    std::for_each(clips.begin(), clips.end(), std::bind2nd(std::mem_fun_ref(&TimedClip::Update), ticks));
}

void TapePlayer::GetClips(Vector<TimedClip>& clips, s32 from, s32 to, s32 offset, s32 length, bbool isReversed)
{
    for (Vector<ClipPlayer*>::Iterator i = m_clips.begin(); i != m_clips.end(); ++i)
    {
        ClipPlayer* player = *i;
        Clip* clip = player->GetClip();
        bbool isInside = 0;
        if (from <= clip->GetEnd() && clip->GetStart() <= to)
            isInside = 1;
        if (clip->IsEnabled() && isInside)
        {
            TapeReferenceClipPlayer* reference = DynamicCast<TapeReferenceClipPlayer>(player, TapeReferenceClipPlayer::c_id);
            if (reference)
            {
                s32 first = Clamp(clip->GetStart(), from, to) - clip->GetStart();
                s32 last = Clamp(clip->GetEnd(), from, to) - clip->GetStart();
                reference->GetClips(clips, first, last, offset + clip->GetStart(), isReversed);
            }
            clips.push_back(TimedClip());
            clips[clips.size() - 1].m_player = player;
            clips[clips.size() - 1].m_offset = offset;
            clips[clips.size() - 1].m_length = length;
            clips[clips.size() - 1].m_start = Max(from, clip->GetStart());
            clips[clips.size() - 1].m_end = Min(clip->GetEnd(), to);
            clips[clips.size() - 1].m_isReversed = isReversed;
        }
    }
}

void TapePlayer::SortClips() { std::stable_sort(m_clips.begin(), m_clips.end(), IsBefore); }

void TapePlayer::GetPlayers(Vector<TapePlayer*>& players) const
{
    for (u32 i = 0; i < GetClipCount(); ++i)
    {
        TapeReferenceClipPlayer* reference =
            DynamicCast<TapeReferenceClipPlayer>(GetClip(i), TapeReferenceClipPlayer::c_id);
        if (reference)
        {
            TapePlayer* player = reference->GetTapePlayer();
            if (player)
            {
                players.push_back(player);
                reference->GetTapePlayer()->GetPlayers(players);
            }
        }
    }
}

void TapePlayer::ClearActors()
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        ClipPlayerWithActor* actor = DynamicCast<ClipPlayerWithActor>(m_clips[i], ClipPlayerWithActor::c_id);
        if (actor)
            actor->ClearActors();
    }
}

void TapePlayer::Notify(bbool isStart, Clip* clip, Actor* actor)
{
    for (u32 i = 0; i < m_listeners.size(); ++i)
    {
        if (isStart)
            m_listeners[i]->OnClipStart(this, clip, actor);
        else
            m_listeners[i]->OnClipStop(this, clip, actor);
    }
}

bbool TapePlayer::IsInClip(f64 ticks, Clip* clip) const
{
    s32 length = clip->GetLength();
    s32 lead = clip->GetLead();
    s32 tail = clip->GetTail();
    bool isBefore = ticks < lead;
    bool isAfter = ticks > length + tail;
    return !isBefore && !isAfter && clip->IsEnabled();
}

bbool TapePlayer::IsStoppedAtEnd() const
{
    Tape::Type type = m_tape->GetType();
    bbool result = 0;
    bbool isUnk2 = type == Tape::Type_Unk2;
    if ((type == Tape::Type_Unk1 || isUnk2) && !m_parent)
        result = 1;
    return result;
}

void TapePlayer::SetTape()
{
    for (u32 i = 0; i < m_clips.size(); ++i)
        m_clips[i]->SetTape(m_tape);
}

void TapePlayer::SetStart(const TapeBeat& tapeStart, const TapeBeat& start)
{
    m_tapeStart = tapeStart;
    m_start = start;
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        if (m_clips[i]->GetClip()->IsEnabled())
            m_clips[i]->SetStart(tapeStart, start);
    }
}

s32 TapePlayer::CreateClips()
{
    if (m_hasClips)
        return 0;
    m_hasClips = 1;
    s32 count = 0;
    for (Vector<Clip*>::Iterator i = m_tape->GetClips().begin(); i != m_tape->GetClips().end(); ++i)
    {
        Clip* clip = *i;
        ClipPlayer* player = ClipPlayerPool::Get().Take(clip, this, m_parent);
        if (player)
        {
            player->SetScene(m_scene);
            player->SetResources(m_resources);
            player->SetActor(m_actor);
            player->SetProviders(m_providers);
            player->SetPlayer(this);
            player->Load();
            player->Prepare();
            AddClip(player);
            player->SetTape(m_tape);
            player->Open(c_first, c_last, m_set);
            player->SetStart(m_tapeStart, m_start);
            player->Prepare(TapeBeat(m_tapeStart), TapeBeat(m_start));
            ++count;
        }
    }
    SortClips();
    ClearActors();
    return count;
}

s32 TapePlayer::DestroyClips()
{
    if (!m_hasClips)
        return 0;
    m_hasClips = 0;
    s32 count = 0;
    for (s32 i = m_clips.size() - 1; i >= 0; --i)
    {
        ClipPlayer* clip = m_clips[i];
        if (ClipPlayerPool::Get().Return(clip))
        {
            clip->Release();
            m_clips.RemoveAt(i);
            ++count;
        }
    }
    return count;
}

TapePlayer* TapePlayer::GetParent() const
{
    if (m_parent)
        return m_parent->GetPlayer();
    return NULL;
}

}  // namespace engine

#include "TapeReferenceClip.h"

#include <math.h>

#include "Engine.h"
#include "ResourceManager.h"
#include "Tape.h"

namespace engine {

static u32 s_count;

u32 TapeReferenceClipPlayer::GetClipId() const { return TapeReferenceClip::c_id; }

void TapeReferenceClipPlayer::Load()
{
    Path& path = GetClip()->GetPath();
    if (path.IsDefault())
        return;
    m_tape = g_engine.m_resources->GetTemplate<Tape>(path, ObjectReference(m_actor));
    if (!m_tape)
        g_engine.m_resources->ReleaseTemplate(path, ObjectReference(m_actor));
    if (m_tape)
    {
        m_tapePlayer = m_tape->CreatePlayer(m_player->GetProviders(), StringId::s_invalid, 0x80000001, 0x7FFFFFFF);
        m_tapePlayer->SetActor(m_actor);
        m_tapePlayer->SetParent(this);
        m_tapePlayer->SetUnk30(m_scene);
        m_tapePlayer->SetResources(m_resources);
        String8 name;
        name.SetFormat("%s_%d", m_tape->GetPath().GetNameWithoutExtension().CStr(), s_count++);
        m_tapePlayer->SetName(name);
        m_tapePlayer->Load();
    }
}

void TapeReferenceClipPlayer::Prepare()
{
    if (m_tapePlayer)
    {
        m_tapePlayer->Prepare();
        UpdateLength();
    }
}

void TapeReferenceClipPlayer::Release()
{
    if (m_tapePlayer)
        m_tapePlayer->Release();
}

void TapeReferenceClipPlayer::Unload()
{
    if (m_tapePlayer)
    {
        m_tapePlayer->Unload();
        m_tapePlayer->GetTape()->DestroyPlayer(m_tapePlayer);
        m_tapePlayer = NULL;
    }
    Path& path = GetClip()->GetPath();
    if (!path.IsDefault() && m_tape)
    {
        g_engine.m_resources->ReleaseTemplate(path, ObjectReference(m_actor));
        m_tape = NULL;
    }
}

void TapeReferenceClipPlayer::Start()
{
    UpdateLength();
    if (m_tapePlayer)
        m_tapePlayer->Start(0);
}

void TapeReferenceClipPlayer::Stop()
{
    if (m_tapePlayer)
        m_tapePlayer->Stop();
}

void TapeReferenceClipPlayer::Update(f64 ticks)
{
    bbool isReversed = 0;
    f64 time = GetTapeTime(ticks, isReversed);
    if (m_tapePlayer)
    {
        m_tapePlayer->SetReversed(isReversed);
        m_tapePlayer->Update(time);
    }
}

void TapeReferenceClipPlayer::SetProvider(u32 id, ActorProvider* provider)
{
    if (m_tapePlayer)
        m_tapePlayer->SetProvider(id, provider);
}

bbool TapeReferenceClipPlayer::IsReady(f64 start, f64 length)
{
    if (m_tapePlayer)
        return m_tapePlayer->IsReady(start, length);
    return 1;
}

void TapeReferenceClipPlayer::Prepare(const TapeBeat& tapeStart, const TapeBeat& start)
{
    if (m_tapePlayer)
        m_tapePlayer->Prepare(tapeStart, start);
}

void TapeReferenceClipPlayer::Open(f64 start, f64 length, u32 set)
{
    if (m_tapePlayer)
        m_tapePlayer->Open(start, length, set);
}

bbool TapeReferenceClipPlayer::IsClosed(f64 start, f64 length)
{
    if (m_tapePlayer)
        return m_tapePlayer->IsClosed(start, length);
    return 1;
}

void TapeReferenceClipPlayer::Close(f64 start, f64 length)
{
    if (m_tapePlayer)
        m_tapePlayer->Close(start, length);
}

void TapeReferenceClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    m_tapePlayer->OnSeek();
}

f64 TapeReferenceClipPlayer::GetTapeTime(f64 ticks, bbool& isReversed) const
{
    isReversed = 0;
    TapeReferenceClip* clip = static_cast<TapeReferenceClip*>(m_clip);
    switch (clip->GetLoop())
    {
    case TapeReferenceClip::Loop_Reverse:
        ticks = clip->GetLength() - ticks;
        isReversed = 1;
        break;
    case TapeReferenceClip::Loop_Unk4:
    case TapeReferenceClip::Loop_Unk5:
    case TapeReferenceClip::Loop_Repeat:
    case TapeReferenceClip::Loop_PingPong:
    {
        s32 length = m_length;
        s32 whole = ticks;
        f64 fraction = ticks - whole;
        ticks = fraction + whole % length;
        bbool isPingPong = clip->GetLoop() == TapeReferenceClip::Loop_PingPong || clip->GetLoop() == TapeReferenceClip::Loop_Unk5;
        if (isPingPong && whole / length % 2 == 1)
        {
            ticks = length - ticks;
            isReversed = 1;
        }
        else if (whole > 0 && 0.0 == ticks)
            ticks = length;
        break;
    }
    }
    return ticks;
}

void TapeReferenceClipPlayer::UpdateLength()
{
    TapeReferenceClip* clip = static_cast<TapeReferenceClip*>(m_clip);
    if (m_tape)
    {
        m_length = m_tape->GetLength();
        if (m_length > clip->GetLength())
            m_length = clip->GetLength();
    }
}

void TapeReferenceClipPlayer::GetClips(Vector<TimedClip>& clips, s32 from, s32 to, s32 offset, bbool isReversed)
{
    UpdateLength();
    TapeReferenceClip* clip = static_cast<TapeReferenceClip*>(m_clip);
    switch (clip->GetLoop())
    {
    case TapeReferenceClip::Loop_None:
        m_tapePlayer->GetClips(clips, from, to, offset, m_length, isReversed);
        break;
    case TapeReferenceClip::Loop_Reverse:
    {
        s32 first = clip->GetLength() - to;
        m_tapePlayer->GetClips(clips, first, clip->GetLength() - from, offset, m_length, !isReversed);
        break;
    }
    case TapeReferenceClip::Loop_Unk4:
    case TapeReferenceClip::Loop_Unk5:
    case TapeReferenceClip::Loop_Repeat:
    case TapeReferenceClip::Loop_PingPong:
    {
        // The last whole round and the rest after it
        u32 count = floor(f64(to) / f64(m_length));
        bbool isRestReversed = 0;
        s32 rest = to % m_length;
        s32 end = to - rest;
        s32 start = from + (count - 1) * m_length;
        bbool isPingPong = clip->GetLoop() == TapeReferenceClip::Loop_PingPong || clip->GetLoop() == TapeReferenceClip::Loop_Unk5;
        if (isPingPong && count % 2 == 1)
            isRestReversed = 1;
        bbool isLastReversed = 0;
        if ((clip->GetLoop() == TapeReferenceClip::Loop_PingPong || clip->GetLoop() == TapeReferenceClip::Loop_Unk5) && (count - 1) % 2 == 1)
            isLastReversed = 1;
        if (count != 0 && from < end)
        {
            s32 first = Max(0L, from - start);
            m_tapePlayer->GetClips(clips, first, m_length, offset + start, m_length, isLastReversed ? !isReversed : isReversed);
        }
        if (rest > 0)
        {
            s32 first = Max(0L, from - end);
            m_tapePlayer->GetClips(clips, first, rest, offset + end, m_length, isRestReversed ? !isReversed : isReversed);
        }
        break;
    }
    }
}

void TapeReferenceClipPlayer::SetTime(f64 ticks) { m_tapePlayer->StartAt(ticks); }

u32 TapeReferenceClipPlayer::GetClassId() const { return c_id; }

bbool TapeReferenceClipPlayer::IsClass(u32 id) const
{
    if (id == c_id)
        return 1;
    return ClipPlayer::IsClass(id);
}

void* TapeReferenceClipPlayer::Create() const { return new (MemoryId_Serializer) TapeReferenceClipPlayer; }

void TapeReferenceClipPlayer::SetActor(const ObjectReference& actor) { m_actor = actor; }

}  // namespace engine

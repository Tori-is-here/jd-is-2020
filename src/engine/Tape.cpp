#include "Tape.h"

#include <float.h>

#include "ClipPlayerPool.h"
#include "Engine.h"
#include "MusicTrackPlayers.h"
#include "MusicPosition.h"
#include "MusicTrackData.h"
#include "Serializer.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void Tape::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Tape::SerializeMembers(Serializer& serializer, u32 flags)
{
    ObjectFactory* clips = &g_engine.m_unk80->m_clipFactory;
    SerializeObjects(serializer, m_clips, clips, flags);
    ObjectFactory* tracks = &g_engine.m_unk80->m_trackFactory;
    SerializeObjects(serializer, m_tracks, tracks, flags);
    ObjectFactory* others = &g_engine.m_unk80->m_tapeFactory484;
    SerializeObjects(serializer, m_unk64, others, flags);
    if ((flags & 0x10000) && !(serializer.m_flags & Serializer::Flag_Unk4))
        OnEdited();
    if ((flags & 0x10000) && !(serializer.m_flags & Serializer::Flag_Unk4))
        OnEdited();
    if ((flags & 0x10000) && !(serializer.m_flags & Serializer::Flag_Unk4))
        OnEdited();
    SerializePaths(serializer, m_actorPaths);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
        serializer.EndEnum();
    }
    serializer.EndCondition();
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    DescribeValue(serializer, Type_Unk0);
    DescribeValue(serializer, Type_Unk1);
    DescribeValue(serializer, Type_Unk2);
    DescribeValue(serializer, Type_Unk3);
    DescribeValue(serializer, Type_Unk4);
    DescribeValue(serializer, Type_Unk5);
    DescribeValue(serializer, Type_Unk6);
    serializer.EndEnum();
    serializer.SerializeU32(NULL, m_barCount);
    serializer.SerializeS32(NULL, m_isFreedAfterPlay);
    serializer.SerializeString(NULL, m_name);
    if ((flags & 0x40) && !(serializer.m_flags & Serializer::Flag_Unk4))
        UpdateLength();
}

Tape::Tape()
{
    m_name = String8::c_empty;
    m_type = Type_Unk2;
    m_barCount = 1;
    m_isFreedAfterPlay = 0;
    m_length = 0;
}

Tape::~Tape() {}

Vector<Clip*>& Tape::GetClips() { return m_clips; }

s32 Tape::GetLength() const { return m_length; }

void Tape::AddClip(Clip* clip) { m_clips.push_back(clip); }

void Tape::FindClips(u32 id, Vector<Clip*>& clips) { FindClips(-FLT_MAX, FLT_MAX, id, clips); }

void Tape::FindClips(f64 from, f64 to, u32 id, Vector<Clip*>& clips)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        if (m_clips[i]->IsClass(id))
        {
            Clip* clip = m_clips[i];
            if (to > clip->GetStart() && from < clip->GetEnd())
                clips.push_back(m_clips[i]);
        }
    }
}

TapePlayer* Tape::CreatePlayer(const ActorProviders& providers, u32 id, s32 start, s32 end)
{
    TapePlayer* player = new (MemoryId_Sequence) TapePlayer(this);
    player->SetProviders(providers);
    for (Vector<Clip*>::Iterator i = m_clips.begin(); i < m_clips.end(); ++i)
    {
        if ((*i)->GetEnd() >= start && (*i)->GetStart() <= end)
        {
            if (id == StringId::s_invalid || id == (*i)->GetClassId())
            {
                if (!ClipPlayerPool::Get().HasClass((*i)->GetPlayerId()))
                {
                    ClipPlayer* clip = (*i)->CreatePlayer();
                    clip->SetProviders(providers);
                    player->AddClip(clip);
                }
            }
        }
    }
    player->SetName(m_path.GetNameWithoutExtension());
    return player;
}

void Tape::DestroyPlayer(TapePlayer* player)
{
    for (u32 i = 0; i < player->GetClipCount(); ++i)
    {
        ClipPlayer* clip = player->GetClip(i);
        if (clip)
            clip->GetClip()->DestroyPlayer(clip);
    }
    delete player;
}

bbool Tape::Load(bbool unk)
{
    m_pathText = m_path.ToString();
    for (u32 i = 0; i < m_clips.size(); ++i)
        m_clips[i]->OnTape();
    return 1;
}

void Tape::Unload(bbool unk)
{
    for (u32 i = 0; i < m_clips.size(); ++i)
        m_clips[i]->OnTape();
}

s32 Tape::GetFirstStart() const
{
    s32 first = 0;
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = DynamicCast<Clip>(m_clips[i], Clip::c_id);
        s32 start = clip->GetStart() + clip->GetLead();
        if (start < first)
            first = start;
    }
    return first;
}

inline s32 Tape::GetLastEnd() const
{
    s32 length = 1;
    for (u32 i = 0; i < m_clips.size(); ++i)
    {
        Clip* clip = m_clips[i];
        if (clip->IsEnabled() && clip->IsCounted())
        {
            s32 end = clip->GetEnd();
            if (end > length)
                length = end;
        }
    }
    return length;
}

void Tape::UpdateLength() { m_length = GetLastEnd(); }

f64 Tape::GetDuration() const
{
    s32 length = m_length;
    f64 duration = 0.0;
    switch (s32(m_type))
    {
    case Type_Unk4:
    case Type_Unk0:
        if (GetSound() && GetSound()->m_trackPlayers)
        {
            const MusicPosition& position = GetSound()->m_trackPlayers->GetPosition(1);
            if (&position)
            {
                const MusicTrackData* data = position.m_data;
                if (data)
                    duration = data->GetTrack().GetTime(Beat(f32(length) / c_ticksPerBeat));
            }
        }
        break;
    case Type_Unk5:
    case Type_Unk1:
        if (GetSound() && GetSound()->m_trackPlayers)
        {
            const MusicPosition& position = GetSound()->m_trackPlayers->GetPosition(0);
            if (&position)
            {
                const MusicTrackData* data = position.m_data;
                if (data)
                    duration = data->GetTrack().GetTime(Beat(f32(length) / c_ticksPerBeat));
            }
        }
        break;
    case Type_Unk2:
        duration = GetHalfOfTicks(length);
        break;
    }
    return duration;
}

void* Tape::CreateUnk6671DFCF(u32 id)
{
    return g_engine.m_unk80->m_tapeFactory484.Create(id);
}

u32 Tape::GetClassId() const { return c_id; }

bbool Tape::IsClass(u32 id) const { return IsClassId(id); }

void* Tape::Create() const { return New(); }

Tape* Tape::New() { return new (MemoryId_Serializer) Tape; }

void Tape::OnEdited() {}

}  // namespace engine

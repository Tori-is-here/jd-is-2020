#include "ClipPlayerPool.h"
#include "AlphaClip.h"
#include "ColorClip.h"
#include "MaterialGraphicDiffuseAlphaClip.h"
#include "ScaleClip.h"
#include "TapeLauncherClip.h"
#include "TranslationClip.h"

namespace engine {

template <class T>
inline bbool IsClass(u32 id) { return T::IsClassId(id); }

template <class T>
inline void* CreateAt(void* memory) { return new (memory) T; }

template <class T>
T* NewPlayer()
{
    return new (MemoryId_Serializer) T;
}

template <class T>
inline void* CreatePlayer() { return NewPlayer<T>(); }

template <class T>
inline void ClipPlayerPool::AddClass()
{
    m_factory.Add(T::c_id, &CreatePlayer<T>, &CreateAt<T>, &IsClass<T>, 4, sizeof(T), 0);
}

ClipPlayerPool::ClipPlayerPool() : m_factory("tapePlayerClip"), m_canFill(true), m_canShrink(true), m_size(100) {}

void ClipPlayerPool::Init() { RegisterClasses(); }

void ClipPlayerPool::RegisterClasses()
{
    AddClass<AlphaClipPlayer>();
    AddClass<ColorClipPlayer>();
    AddClass<MaterialGraphicDiffuseAlphaClipPlayer>();
    AddClass<SizeClipPlayer>();
    AddClass<TapeLauncherClipPlayer>();
    AddClass<TranslationClipPlayer>();
    Fill(AlphaClipPlayer::c_id, m_size);
    Fill(ColorClipPlayer::c_id, m_size);
    Fill(MaterialGraphicDiffuseAlphaClipPlayer::c_id, m_size);
    Fill(SizeClipPlayer::c_id, m_size);
    Fill(TapeLauncherClipPlayer::c_id, m_size);
    Fill(TranslationClipPlayer::c_id, m_size);
}

void ClipPlayerPool::Fill(u32 id, u32 count)
{
    Players& players = m_players[id];
    for (u32 i = 0; i < count; ++i)
        players.push_back(static_cast<ClipPlayer*>(m_factory.Create(id)));
    m_counts[id].m_value += count;
}

void ClipPlayerPool::Shrink(u32 id, u32 count)
{
    Players& players = m_players[id];
    for (u32 i = 0; i < count; ++i)
    {
        ClipPlayer* player = players.back();
        players.pop_back();
        player->Release();
        player->Unload();
        delete player;
    }
    m_counts[id].m_value -= count;
}

bbool ClipPlayerPool::HasClass(u32 id) const
{
    if (!const_cast<ClipPlayerPool*>(this)->m_factory.Find(id))
        return 0;
    return 1;
}

ClipPlayer* ClipPlayerPool::Take(Clip* clip, TapePlayer* player, ClipPlayer* parent)
{
    u32 id = clip->GetPlayerId();
    if (!m_factory.Find(id))
        return NULL;
    Players& players = m_players[id];
    if (players.empty())
    {
        if (m_canFill)
            Fill(id, m_size);
        else
            return NULL;
    }
    ClipPlayer* result = players.back();
    players.pop_back();
    result->SetClip(clip);
    result->SetPlayer(player);
    result->SetParent(parent);
    result->SetActive(0);
    return result;
}

bbool ClipPlayerPool::Return(ClipPlayer* player)
{
    if (!m_factory.Find(player->GetClassId()))
        return 0;
    u32 id = player->GetClassId();
    Players& players = m_players[id];
    if (m_canShrink && players.size() + 1 >= m_size * 2)
        Shrink(id, m_size);
    player->Clear();
    players.push_back(player);
    return 1;
}

}  // namespace engine

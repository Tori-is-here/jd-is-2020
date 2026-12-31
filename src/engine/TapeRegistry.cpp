#include "TapeCaseComponent.h"

namespace engine {

TapeRegistry::TapeRegistry() : m_unk3C(0) {}

void TapeRegistry::Update(f64 time)
{
    for (u32 i = 0; i < m_cases.size(); ++i)
        m_cases[i]->Update(time);
}

void TapeRegistry::AddPlayer(s32 kind, ObjectReference scene, TapePlayer* player, const StringId& label)
{
    if (kind == Kind_Unlisted)
        return;
    if (!m_players.Contains(scene))
        m_players.Add(scene, Vector<Entry>());
    Vector<Entry>& entries = m_players.Get(scene);
    entries.push_back(Entry(label, player));

    Vector<ObjectReference>& listeners = m_listeners.Get(scene);
    for (u32 j = 0; j < listeners.size(); ++j)
    {
        TapeListener* listener = static_cast<TapeListener*>(listeners[j].Get());
        if (listener)
            listener->OnTapeAdded(player);
    }
}

// Where the entry of the player is
template <class T>
static inline typename Vector<T>::Iterator FindPlayer(Vector<T>& entries, TapePlayer* player)
{
    typename Vector<T>::Iterator i = entries.begin();
    for (; i != entries.end(); ++i)
    {
        if (i->m_player == player)
            break;
    }
    return i;
}

void TapeRegistry::RemovePlayer(s32 kind, ObjectReference scene, TapePlayer* player)
{
    if (kind == Kind_Unlisted)
        return;
    Vector<Entry>& entries = m_players.Get(scene);
    Vector<Entry>::Iterator i = FindPlayer(entries, player);
    *i = entries.back();
    entries.pop_back();
    if (entries.size() == 0)
        m_players.Remove(scene);

    Vector<ObjectReference>& listeners = m_listeners.Get(scene);
    for (u32 j = 0; j < listeners.size(); ++j)
    {
        TapeListener* listener = static_cast<TapeListener*>(listeners[j].Get());
        if (listener)
            listener->OnTapeRemoved(player);
    }
}

void TapeRegistry::AddListener(ObjectReference scene, BaseObject* listener)
{
    ObjectReference reference = listener->GetHandle();
    if (!m_listeners.Contains(scene))
        m_listeners.Add(scene, Vector<ObjectReference>());
    m_listeners.Get(scene).push_back(reference);
}

void TapeRegistry::RemoveListener(ObjectReference scene, BaseObject* listener)
{
    ObjectReference reference = listener->GetHandle();
    Vector<ObjectReference>& listeners = m_listeners.Get(scene);
    listeners.erase(Find(listeners.begin(), listeners.end(), reference));
    if (listeners.size() == 0)
        m_listeners.Remove(scene);
}

void TapeRegistry::GetPlayers(ObjectReference scene, Vector<TapePlayer*>& players, const StringId& label)
{
    Vector<Entry>& entries = m_players.Get(scene);
    players.clear();
    for (u32 i = 0; i < entries.size(); ++i)
    {
        Entry& entry = entries[i];
        if (entry.m_label == label)
            players.push_back(entry.m_player);
    }
}

}  // namespace engine

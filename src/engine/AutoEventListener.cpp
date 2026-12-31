#include "AutoEventListener.h"

namespace engine {

AutoEventListener::AutoEventListener() {}

AutoEventListener::~AutoEventListener() { StopListening(); }

bbool AutoEventListener::Listen(EventSender* sender, u32 event)
{
    for (Vector<Entry>::Iterator i = m_entries.begin(); i != m_entries.end(); ++i)
    {
        if (i->m_sender == sender && event == i->m_event)
            return 0;
    }
    m_entries.push_back(Entry(event, sender));
    sender->AddListener(event, this);
    return 1;
}

bbool AutoEventListener::StopListening(EventSender* sender, u32 event)
{
    Vector<Entry>::Iterator end = m_entries.end();
    for (Vector<Entry>::Iterator i = m_entries.begin(); i != end; ++i)
    {
        if (i->m_sender == sender && event == i->m_event)
        {
            i->m_sender->RemoveListener(i->m_event, this);
            m_entries.erase(i);
            return 1;
        }
    }
    return 0;
}

void AutoEventListener::StopListening(EventSender* sender)
{
    Vector<Entry>::Iterator i = m_entries.begin();
    while (i != m_entries.end())
    {
        if (i->m_sender == sender)
        {
            i->m_sender->RemoveListener(i->m_event, this);
            m_entries.erase(i);
        }
        else
            ++i;
    }
}

void AutoEventListener::StopListening()
{
    for (Vector<Entry>::Iterator i = m_entries.begin(); i != m_entries.end(); ++i)
    {
        if (i->m_sender)
            i->m_sender->RemoveListener(i->m_event, this);
    }
    m_entries.clear();
}

}  // namespace engine

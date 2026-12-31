#include "GameEvent.h"

#include "Engine.h"
#include "Memory.h"

namespace engine {

EventSender::EventSender(const String8& name, bbool threadSafe) : m_factory(NULL), m_mutex(NULL)
{
    if (threadSafe)
    {
        m_mutex = new (MemoryId_Thread) Mutex;
        m_mutex->Init();
    }
}

EventSender::~EventSender()
{
    if (m_mutex)
    {
        m_mutex->Shutdown();
        delete m_mutex;
        m_mutex = NULL;
    }
}

void EventSender::AddListener(u32 event, EventListener* listener)
{
    ScopedLock lock(m_mutex);
    UpdateFactory();
    ObjectFactory::Entry* entry = NULL;
    if (m_factory)
        entry = m_factory->Find(event);
    if (!CanAddListener(event, listener))
        return;
    Vector<EventListener*>* listeners = NULL;
    for (u32 i = 0; i < m_lists.size(); ++i)
    {
        ListenerList& list = m_lists[i];
        if (event == list.m_event.Get())
            listeners = &list.m_listeners;
        else if (entry && entry->m_isClass(list.m_event.Get()))
        {
            // It already gets all events of a base class
            if (list.m_listeners.FindIndex(listener) != -1)
                return;
        }
        else if (m_factory)
        {
            ObjectFactory::Entry* other = m_factory->Find(list.m_event.Get());
            if (other && other->m_isClass(event))
            {
                s32 index = list.m_listeners.FindIndex(listener);
                if (index != -1)
                    list.m_listeners.SwapRemove(index);
                // This skips the list that takes its place
                if (!list.m_listeners.size())
                    m_lists.ReplaceByLast(i);
            }
        }
    }
    if (listeners)
    {
        if (listeners->FindIndex(listener) == -1)
            listeners->push_back(listener);
    }
    else
    {
        MemoryManager::Get()->PushHeaps(MemoryManager::Heaps_Mem1);
        m_lists.push_new();
        MemoryManager::Get()->PopHeaps();
        ListenerList& list = m_lists.back();
        list.m_event = event;
        list.m_listeners.push_back(listener);
    }
    OnListenerAdded(event, listener);
}

void EventSender::RemoveListener(u32 event, EventListener* listener)
{
    ScopedLock lock(m_mutex);
    UpdateFactory();
    for (s32 i = m_lists.size() - 1; i >= 0; --i)
    {
        ListenerList& list = m_lists[i];
        bool isClass = IsEqual(list.m_event.Get(), event);
        if (!isClass && m_factory)
        {
            ObjectFactory::Entry* entry = m_factory->Find(list.m_event.Get());
            if (entry)
                isClass |= entry->m_isClass(event);
        }
        if (isClass)
        {
            s32 index = list.m_listeners.FindIndex(listener);
            if (index != -1)
            {
                list.m_listeners.SwapRemove(index);
                if (!list.m_listeners.size())
                    m_lists.ReplaceByLast(i);
            }
        }
    }
}

void EventSender::RemoveListener(EventListener* listener)
{
    ScopedLock lock(m_mutex);
    for (s32 i = m_lists.size() - 1; i >= 0; --i)
    {
        ListenerList& list = m_lists[i];
        Vector<EventListener*>& listeners = list.m_listeners;
        s32 index = listeners.FindIndex(listener);
        if (index != -1)
        {
            listeners.SwapRemove(index);
            if (!listeners.size())
                m_lists.ReplaceByLast(i);
        }
    }
}

// Locks a mutex, if there is one
class OptionalLock {
public:
    OptionalLock(Mutex* mutex) : m_mutex(mutex)
    {
        if (m_mutex)
            m_mutex->Lock();
    }
    ~OptionalLock()
    {
        if (m_mutex)
            m_mutex->Unlock();
    }

private:
    Mutex* const m_mutex;
};

bbool EventSender::HasListener(u32 event, EventListener* listener)
{
    OptionalLock lock(m_mutex);
    for (Vector<ListenerList>::Iterator i = m_lists.begin(); i != m_lists.end(); ++i)
    {
        if (i->m_event == StringId(event))
        {
            if (listener && i->m_listeners.FindIndex(listener) == -1)
                return 0;
            return 1;
        }
    }
    return 0;
}

void EventSender::Send(GameEvent* event, EventListener* listener)
{
    if (!listener)
    {
        Send(event);
        return;
    }
    ScopedLock lock(m_mutex);
    if (!BeginSending(event))
        return;
    for (Vector<ListenerList>::Iterator i = m_lists.begin(); i != m_lists.end(); ++i)
    {
        if (event->IsClass(i->m_event.Get()))
        {
            event->m_sender = this;
            for (Vector<EventListener*>::Iterator j = i->m_listeners.begin(); j != i->m_listeners.end(); ++j)
            {
                EventListener* x = *j;
                if (listener == x && CanSendTo(event, x))
                    x->ReceiveEvent(event);
            }
        }
    }
    EndSending(event);
}

void EventSender::Send(GameEvent* event)
{
    ScopedLock lock(m_mutex);
    if (!BeginSending(event))
        return;
    for (Vector<ListenerList>::Iterator i = m_lists.begin(); i != m_lists.end(); ++i)
    {
        if (event->IsClass(i->m_event.Get()))
        {
            event->m_sender = this;
            for (Vector<EventListener*>::Iterator j = i->m_listeners.begin(); j != i->m_listeners.end(); ++j)
            {
                EventListener* listener = *j;
                if (CanSendTo(event, listener))
                    listener->ReceiveEvent(event);
            }
        }
    }
    EndSending(event);
}

void EventSender::UpdateFactory()
{
    if (!m_factory)
    {
        if (g_engine.m_unk80)
            m_factory = &g_engine.m_unk80->m_eventFactory;
    }
    else if (!g_engine.m_unk80 || !&g_engine.m_unk80->m_eventFactory)
        m_factory = NULL;
}

}  // namespace engine

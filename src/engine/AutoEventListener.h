#ifndef ENGINE_AUTO_EVENT_LISTENER_H
#define ENGINE_AUTO_EVENT_LISTENER_H

#include "GameEvent.h"

namespace engine {

// Remembers what it listens to, and stops listening when it is deleted
class AutoEventListener : public EventListener {
public:
    // An event of a sender that it listens to
    struct Entry {
        Entry(u32 event, EventSender* sender) : m_event(event), m_sender(sender) {}

        u32 m_event;
        EventSender* m_sender;
    };

    AutoEventListener();
    virtual ~AutoEventListener();

    virtual void ReceiveEvent(GameEvent* event) {}
    virtual String8 GetListenerName() { return "AutoEventListener"; }
    // These return whether something changed
    virtual bbool Listen(EventSender* sender, u32 event);
    virtual bbool StopListening(EventSender* sender, u32 event);
    virtual void StopListening(EventSender* sender);
    virtual void StopListening();
    virtual Vector<Entry>& GetEntries() { return m_entries; }

private:
    Vector<Entry> m_entries;
};

}  // namespace engine

#endif  // ENGINE_AUTO_EVENT_LISTENER_H

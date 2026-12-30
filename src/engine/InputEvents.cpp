#include "InputEvents.h"

#include "Engine.h"

namespace engine {

InputEvents::InputEvents()
{
    for (u32 i = 0; i < Mouse_Buttons; ++i)
        m_unk1C[i] = 0;
    for (u32 i = 0; i < Mouse_Buttons; ++i)
        m_unkA28[i] = 0;
    m_unkA70 = 3;
    if (GetConfig()->m_trc)
        m_trc = 1;
    else
        m_trc = 0;
    for (u32 i = 0; i < Key_Count; ++i)
    {
        m_keys[i] = KeyState_Released;
        m_keyTimes[i] = 0.0f;
    }
    for (u32 i = 0; i < Button_Count; ++i)
    {
        switch (i)
        {
        case 0:
        case 1:
        case 2:
        case 3:
        case 6:
        case 7:
            m_buttonKinds[i] = 1;
            break;
        case 14:
        case 15:
            m_buttonKinds[i] = 2;
            break;
        case 4:
        case 5:
            m_buttonKinds[i] = 8;
            break;
        case 8:
        case 9:
        case 10:
        case 11:
            m_buttonKinds[i] = 4;
            break;
        case 16:
        case 17:
            m_buttonKinds[i] = 0x10;
            break;
        default:
            m_buttonKinds[i] = 0x80;
            break;
        }
    }
    m_textState = TextState_Accepted;
    m_maxLength = -1;
}

void InputEvents::Init()
{
    u32 count = GetControllerCount();
    m_unkA78.resize(count);
    for (u32 i = 0; i < count; ++i)
        m_unkA78[i] = 0;
    m_unkA84.resize(count);
    for (u32 i = 0; i < count; ++i)
        m_unkA84[i] = 0;
    OnInit();
}

void InputEvents::AddListener(InputListener* listener, u32 priority)
{
    Listener entry;
    entry.m_listener = listener;
    entry.m_priority = priority;
    for (u32 i = 0; i < m_listeners.GetSize(); ++i)
    {
        if (m_listeners[i].m_priority > priority)
        {
            m_listeners.Insert(i, entry);
            return;
        }
    }
    m_listeners.Add(entry);
}

InputEvents::~InputEvents()
{
    Shutdown();
    m_listeners.Clear();
}

InputEvents::KeyState InputEvents::GetKey(s32 key)
{
    return m_keys[key];
}

void InputEvents::GetAxes(u32 controller, u32 unk, f32* axes, u32 count)
{
    for (u32 i = 0; i < count; ++i)
        axes[i] = 0.0f;
}

void InputEvents::GetButtonKinds(u32 controller, u8* kinds, u32 count)
{
    CopyMemory(kinds, m_buttonKinds, count);
}

void InputEvents::GetButtons(u32 controller, u32 unk, u32* buttons, u32 count)
{
    for (u32 i = 0; i < count; ++i)
        buttons[i] = 0;
}

void InputEvents::SendEvents()
{
    u32 count = m_events.GetSize();
    for (u32 i = 0; i < count && i < m_events.GetSize(); ++i)
    {
        Event event = m_events[0];
        m_events.RemoveFirst();
        switch (event.m_type)
        {
        case EventType_Key:
        {
            s32 key = event.m_a;
            s32 state = event.m_b;
            switch (state)
            {
            case KeyState_Pressed:
                m_keys[key] = KeyState_Pressed;
                break;
            case KeyState_Released:
                m_keys[key] = KeyState_Released;
                break;
            }
            for (u32 i = 0; i < m_listeners.GetSize(); ++i)
            {
                if (!m_listeners[i].m_listener->OnKey(key, state))
                    break;
            }
            break;
        }
        case EventType_MouseButton:
        {
            s32 button = event.m_a;
            s32 state = event.m_b;
            for (u32 i = 0; i < m_listeners.GetSize(); ++i)
            {
                if (!m_listeners[i].m_listener->OnMouseButton(button, state))
                    break;
            }
            break;
        }
        case EventType_MouseMove:
        {
            s32 x = event.m_a;
            s32 y = event.m_b;
            for (u32 i = 0; i < m_listeners.GetSize(); ++i)
            {
                if (!m_listeners[i].m_listener->OnMouseMove(x, y))
                    break;
            }
            break;
        }
        case EventType_MouseWheel:
        {
            s32 wheel = event.m_a;
            s32 distance = event.m_b;
            for (u32 i = 0; i < m_listeners.GetSize(); ++i)
            {
                if (!m_listeners[i].m_listener->OnMouseWheel(wheel, distance))
                    break;
            }
            break;
        }
        }
    }
}

void InputEvents::OpenText(const TextRequest& request)
{
    m_textState = TextState_Open;
    m_maxLength = request.m_maxLength;
}

void InputEvents::CloseText(bbool cancel)
{
    if (cancel)
    {
        m_text.Clear();
        m_textState = TextState_Canceled;
    }
    else
        m_textState = TextState_Accepted;
}

}  // namespace engine

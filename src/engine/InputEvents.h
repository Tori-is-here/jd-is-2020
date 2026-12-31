#ifndef ENGINE_INPUT_EVENTS_H
#define ENGINE_INPUT_EVENTS_H

#include "Singleton.h"
#include "SmallVector.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

// Someone who wants to know what is pressed. Each function returns 0 if the
// listeners after this one shouldn't get the event. The names are guesses
class InputListener {
public:
    virtual ~InputListener() {}
    virtual bbool OnMouseButton(s32 button, s32 state) = 0;
    virtual bbool OnMouseMove(s32 x, s32 y) = 0;
    virtual bbool OnMouseWheel(s32 wheel, s32 distance) = 0;
    virtual bbool OnKey(s32 key, s32 state) = 0;
};

// The state of the keyboard, the mouse and the controllers, and who wants to
// know about it. The names are guesses
class InputEvents : public Singleton<InputEvents> {
public:
    enum {
        Key_Count = 320,
        Button_Count = 32,
        Mouse_Buttons = 3
    };
    enum KeyState { KeyState_Released, KeyState_Pressed };
    enum EventType { EventType_Key, EventType_MouseButton, EventType_MouseMove, EventType_MouseWheel };
    enum TextState { TextState_Open, TextState_Accepted, TextState_Canceled };

    struct Event {
        EventType m_type;
        s32 m_a;
        s32 m_b;
    };
    struct Listener {
        InputListener* m_listener;
        u32 m_priority;
    };
    // A text that the player should type
    struct TextRequest {
        u8 m_unk0[8];
        s32 m_maxLength;
    };

    InputEvents();

    // The bits are controllers whose speakers play a sound
    void StartSpeakers(u32 controllers);
    void StopSpeakers(u32 controllers);

    virtual ~InputEvents();
    virtual bbool Unk0C() { return 0; }
    virtual u32 GetControllerCount() { return 0; }
    virtual void GetAxes(u32 controller, u32 unk, f32* axes, u32 count);
    virtual void Unk18(u32 controller, u32 unk, f32* data, u32 count)
    {
        for (u32 i = 0; i != count; ++i)
            *data++ = 0.0f;
    }
    virtual void GetButtons(u32 controller, u32 unk, u32* buttons, u32 count);
    virtual void Unk20(u32 controller, u32 unk, u32* data, u32 count)
    {
        for (u32 i = 0; i != count; ++i)
            *data++ = 0;
    }
    virtual void GetButtonKinds(u32 controller, u8* kinds, u32 count);
    virtual void Unk28() {}
    virtual u32 GetUnkA78(u32 controller) { return controller < m_unkA78.size() ? m_unkA78[controller] : 0; }
    virtual bbool Unk30() { return 0; }
    virtual void Unk34() {}
    virtual bbool Unk38() { return 1; }
    virtual void Init();
    virtual void Unk40() {}
    virtual void Unk44() {}
    virtual void Unk48() {}
    virtual void Unk4C() {}
    virtual void Unk50() {}
    virtual void Unk54() {}
    virtual void Unk58() {}
    virtual bbool Unk5C() { return 0; }
    virtual bbool Unk60() { return 0; }
    virtual void Unk64() {}
    virtual void Unk68() {}
    virtual void Unk6C() {}
    virtual void Unk70() {}
    virtual bbool Unk74() { return 0; }
    virtual void Unk78() {}
    virtual void Unk7C() {}
    virtual bbool HasHeadphones() { return 0; }
    virtual void OnInit() {}
    virtual void Shutdown() {}
    virtual void OpenText(const TextRequest& request);
    virtual void CloseText(bbool cancel);
    virtual void Unk94() {}
    virtual String8& GetText()
    {
        m_text.Truncate(m_maxLength);
        return m_text;
    }
    virtual void SetText(const String8& x)
    {
        m_text.Set(x);
        m_text.Truncate(m_maxLength);
    }
    virtual bbool UnkA0() { return 1; }
    virtual bbool UnkA4() { return 0; }
    virtual bbool UnkA8() { return 0; }
    virtual bbool UnkAC() { return 1; }
    virtual bbool UnkB0() { return 0; }
    virtual bbool UnkB4() { return 0; }
    virtual bbool UnkB8() { return 0; }
    virtual void SetFrameTime(f32 time) {}

    // Those with a lower priority get the events first
    void AddListener(InputListener* listener, u32 priority);
    KeyState GetKey(s32 key);
    // Tells the listeners about the events since the last time
    void SendEvents();

protected:
    SmallVector<Listener, 1, 5> m_listeners;
    u32 m_unk1C[Mouse_Buttons];
    KeyState m_keys[Key_Count];
    f32 m_keyTimes[Key_Count];
    u32 m_unkA28[Mouse_Buttons];
    SmallVector<Event, 1, 5> m_events;
    u8 m_buttonKinds[Button_Count];
    u32 m_unkA70;
    u32 m_trc;
    Vector<u32> m_unkA78;
    Vector<s32> m_unkA84;
    TextState m_textState;
    String8 m_text;
    s32 m_maxLength;
};

}  // namespace engine

#endif  // ENGINE_INPUT_EVENTS_H

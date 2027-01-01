#ifndef ENGINE_GAME_EVENT_H
#define ENGINE_GAME_EVENT_H

#include "AuxReverbParams.h"
#include "Color.h"
#include "Matrix44.h"
#include "ObjectFactory.h"
#include "SoundHandle.h"
#include "StringId.h"
#include "ObjectReference.h"
#include "Path.h"
#include "SoundSettings.h"
#include "Vec.h"
#include "../videodecoder/InStream.h"

namespace engine {

class EventSender;
class SoundCommand;
class Mutex;

// Something that objects tell each other. It is called an event in the game's
// data, but that is also the name of the class that threads wait for
class GameEvent : public FactoryObject {
public:
    static const u32 c_id = 0x2E0A36E9;

    GameEvent() : m_unk4(0), m_sender(NULL), m_unkC(0) {}

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) GameEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ObjectReference Unk20() { return ObjectReference(); }
    virtual void Unk24(const ObjectReference& x) {}
    virtual bbool Unk28() { return 0; }
    virtual void Unk2C(bbool x) {}

    u32 m_unk4;
    EventSender* m_sender;
    u32 m_unkC;
};

class EventListener {
public:
    virtual ~EventListener() {}
    virtual void ReceiveEvent(GameEvent* event) = 0;
    virtual String8 GetListenerName() = 0;
};

// The name is in a template so that the files share it
template <class T>
struct ListenerName {
    static char s_name[];
};

template <class T>
char ListenerName<T>::s_name[] = "_Listener";

// Passes events on to the listeners that asked for them
class EventSender : public EventListener {
public:
    EventSender(const String8& name, bbool threadSafe);
    virtual ~EventSender();

    virtual void ReceiveEvent(GameEvent* event) { Send(event); }
    virtual String8 GetListenerName() { return ListenerName<EventSender>::s_name; }
    virtual bbool Unk14() { return 0; }
    virtual bbool CanAddListener(u32 event, EventListener* listener) { return listener != this; }
    virtual bbool BeginSending(GameEvent* event) { return 1; }
    virtual bbool CanSendTo(GameEvent* event, EventListener* listener) { return 1; }
    virtual void EndSending(GameEvent* event) {}
    virtual void OnListenerAdded(u32 event, EventListener* listener) {}

    void Send(GameEvent* event);
    // Sends it to one of the listeners, or to all if it is NULL
    void Send(GameEvent* event, EventListener* listener);
    // Whether the listener gets the event. NULL stands for any listener
    bbool HasListener(u32 event, EventListener* listener);
    void AddListener(u32 event, EventListener* listener);
    void RemoveListener(u32 event, EventListener* listener);
    void RemoveListener(EventListener* listener);

protected:
    // Who wants the events of a class
    struct ListenerList {
        ListenerList() {}
        ListenerList& operator=(const ListenerList& x) NEVER_INLINE
        {
            m_event = x.m_event;
            m_listeners = x.m_listeners;
            return *this;
        }

        StringId m_event;
        Vector<EventListener*> m_listeners;
    };

    // Gets the factory that knows which classes events are derived from
    void UpdateFactory();

    Vector<ListenerList> m_lists;
    ObjectFactory* m_factory;
    Mutex* m_mutex;
};

// Starts or stops something
class EventTrigger : public GameEvent {
public:
    static const u32 c_id = 0x500D33CE;

    EventTrigger() : m_unk10(0), m_start(0), m_unk1C(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventTrigger; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ObjectReference Unk20() { return m_unk18; }
    virtual void Unk24(const ObjectReference& x) { m_unk18 = x; }
    virtual bbool Unk28() { return m_unk1C; }
    virtual void Unk2C(bbool x) { m_unk1C = x; }

    bbool IsStart() const { return m_start; }

private:
    u32 m_unk10;
    bbool m_start;
    ObjectReference m_unk18;
    bbool m_unk1C;
};

// Moves an object to another place at once
class EventTeleport : public GameEvent {
public:
    static const u32 c_id = 0x4017E956;

    EventTeleport() : m_hasTransform(1), m_position(Vec3::c_zero), m_angle(0.0f), m_reset(0), m_unk28(0), m_unk2C(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventTeleport; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    bbool HasTransform() const { return m_hasTransform; }
    const Vec3& GetPosition() const { return m_position; }
    f32 GetAngle() const { return m_angle; }
    bbool IsReset() const { return m_reset; }
    void SetPlace(const Vec3& position, f32 angle)
    {
        m_position = position;
        m_angle = angle;
    }

private:
    bbool m_hasTransform;
    Vec3 m_position;
    f32 m_angle;
    bbool m_reset;
    u32 m_unk28;
    u32 m_unk2C;
};

class EventUnk4ED0D69F : public GameEvent {
public:
    static const u32 c_id = 0x4ED0D69F;

    EventUnk4ED0D69F() : m_unk10(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventUnk4ED0D69F; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    u32 m_unk10;
};

class EventVideoCapture : public GameEvent {
public:
    static const u32 c_id = 0x7292D0DF;

    EventVideoCapture() : m_unk10(1) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventVideoCapture; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    bbool m_unk10;
    Path m_path;
};

// Says which animation ends
class EventAnimChanged : public GameEvent {
public:
    static const u32 c_id = 0x091EBDD8;

    EventAnimChanged() {}
    EventAnimChanged(StringId name) : m_name(name) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventAnimChanged; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    StringId m_name;
};

// How the volume of a bus changes
struct BusFade {
    BusFade() : m_duration(0.0f), m_isFadeIn(0) {}

    StringId m_name;
    StringId m_bus;
    f32 m_duration;
    bool m_isFadeIn;
};

// Changes the volume of a part of the sounds slowly
class EventBusFade : public GameEvent {
public:
    static const char* GetTypeName() NEVER_INLINE { return NULL; }

    static const u32 c_id = 0x3B1FABE9;

    EventBusFade() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventBusFade; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    BusFade m_fade;
};

// Gives a new value to an input of an object
class EventSetFloatInput : public GameEvent {
public:
    static const u32 c_id = 0x302A1685;

    EventSetFloatInput() : m_value(0.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventSetFloatInput; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    const StringId& GetName() const { return m_name; }
    f32 GetValue() const { return m_value; }

private:
    StringId m_name;
    f32 m_value;
};

// Plays a part of a music
class EventPlayMusic : public GameEvent {
public:
    static const u32 c_id = 0x8964ECD0;

    EventPlayMusic() { Reset(); }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventPlayMusic; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    void Reset();

    bbool IsSet() const { return m_unk10.IsValid(); }
    u32 GetMusic() const { return m_music; }
    StringId GetPart() const { return m_part; }
    f32 GetFadeInTime() const { return m_fadeInTime; }
    f32 GetFadeOutTime() const { return m_fadeOutTime; }
    f32 GetVolume() const { return m_volume.m_decibels; }
    u32 GetUnk28() const { return m_unk28; }
    bbool GetUnk2C() const { return m_unk2C; }
    f32 GetUnk30() const { return m_unk30; }
    StringId GetBus() const { return m_bus; }
    f32 GetDelay() const { return m_delay; }

private:
    StringId m_unk10;
    u32 m_music;
    StringId m_part;
    f32 m_fadeInTime;
    f32 m_fadeOutTime;
    Volume m_volume;
    u32 m_unk28;
    bbool m_unk2C;
    f32 m_unk30;
    StringId m_bus;
    f32 m_delay;
};

// Starts or stops a BusMix
class EventBusMix : public GameEvent {
public:
    static const u32 c_id = 0xAEA6BBF0;

    static const char* GetTypeName() NEVER_INLINE { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    EventBusMix() : m_name(StringId::c_invalid), m_isStart(1) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventBusMix; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ~EventBusMix() {}

    StringId m_name;
    String8 m_text;
    bbool m_isStart;
    BusMix m_mix;
};

inline const char* EventBusMix::GetName() { return NULL; }

// A video has ended
class EventMovieEnd : public GameEvent {
public:
    static const u32 c_id = 0xA9349E76;

    EventMovieEnd() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventMovieEnd; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

class EventGroupAction : public GameEvent {
public:
    static const u32 c_id = 0xD61DD8DC;

    EventGroupAction() : m_action(-1), m_group(StringId::c_invalid) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) EventGroupAction; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

private:
    s32 m_action;
    StringId m_group;
};

class EventReset : public GameEvent {
public:
    static const u32 c_id = 0x980EC475;
};

class EventDie : public GameEvent {
public:
    static const u32 c_id = 0x771044C1;
};

// Sets the speed of the metronome
class EventMetronomeSetBPM : public GameEvent {
public:
    static const u32 c_id = 0x444B5170;

    u32 GetBeatsPerMinute() const { return m_beatsPerMinute; }

private:
    u32 m_beatsPerMinute;
};

// Removes the particles of something
class EventUnk42BB4EF3 : public GameEvent {
public:
    static const u32 c_id = 0x42BB4EF3;
};

class EventPlayMovie : public GameEvent {
public:
    static const u32 c_id = 0x2F8DA1FF;
};

// A video can't be played. The name is a guess
class EventPleoError : public GameEvent {
public:
    static const u32 c_id = 0x10EC2A7E;

    EventPleoError() : m_error(), m_isAdaptive(0) {}
    EventPleoError(const videodecoder::DecoderError& error, bbool isAdaptive) : m_error(error), m_isAdaptive(isAdaptive)
    {
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void* Create() const { return new (MemoryId_Serializer) EventPleoError; }

private:
    videodecoder::DecoderError m_error;
    bbool m_isAdaptive;
};

// A video has to wait until more of it is loaded, or doesn't have to wait
// anymore. The name is a guess
class EventPleoStarving : public GameEvent {
public:
    static const u32 c_id = 0x002C3407;

    EventPleoStarving() : m_isStarving(1) {}
    EventPleoStarving(bbool isStarving) : m_isStarving(isStarving) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual void* Create() const { return new (MemoryId_Serializer) EventPleoStarving; }

private:
    bbool m_isStarving;
};

class EventUnk72A2AA9D : public GameEvent {
public:
    static const u32 c_id = 0x72A2AA9D;
};

class EventCameraShake : public GameEvent {
public:
    static const u32 c_id = 0x1B58CF43;

    const StringId& GetName() const { return m_name; }

private:
    StringId m_name;
};

class EventCameraIgnoreShake : public GameEvent {
public:
    static const u32 c_id = 0x6D2CA7CB;

    bbool IsIgnored() const { return m_ignore; }

private:
    bbool m_ignore;
};

class EventSetUintInput : public GameEvent {
public:
    static const u32 c_id = 0x603D2117;

    const StringId& GetName() const { return m_name; }
    u32 GetValue() const { return m_value; }

private:
    StringId m_name;
    u32 m_value;
};

class EventSetBusVolume : public GameEvent {
public:
    static const u32 c_id = 0x6241355A;

    f32 GetTime() const { return m_time; }

    StringId m_bus;
    Volume m_volume;
    f32 m_time;
};

class EventSetBusFilter : public GameEvent {
public:
    static const u32 c_id = 0x136F9CA4;

    SoundBus_Template::FilterType GetType() const { return m_type; }
    f32 GetFrequency() const { return m_frequency; }

    StringId m_bus;
    f32 m_frequency;
    SoundBus_Template::FilterType m_type;
};

class EventSetBusPitch : public GameEvent {
public:
    static const u32 c_id = 0x73B21DD0;

    f32 GetPitch() const { return m_pitch; }

    StringId m_bus;
    f32 m_pitch;
};

// The name is a guess
class EventSetReverbParams : public GameEvent {
public:
    static const u32 c_id = 0xCEDE3BFA;

    u32 m_effect;
    f32 m_time;
    AuxReverbParams m_params;
};

// The name is a guess
class EventSetBusEffect : public GameEvent {
public:
    static const u32 c_id = 0x990E6AE9;

    u32 GetEffect() const { return m_effect; }
    f32 GetVolume() const { return m_volume; }

    StringId m_bus;
    u32 m_effect;
    f32 m_volume;
};

// Does several things to the sound at once
class EventSoundCommand : public GameEvent {
public:
    static const u32 c_id = 0xDB5E61B6;

    Vector<SoundCommand*> m_commands;
};

class EventStopMusic : public GameEvent {
public:
    static const u32 c_id = 0x88670D2A;

    u32 GetMusic() const { return m_music; }
    f32 GetFadeTime() const { return m_fadeTime; }
    bbool IsOnNext() const { return m_isOnNext; }

private:
    StringId m_unk10;
    u32 m_music;
    f32 m_fadeTime;
    bbool m_isOnNext;  // stops when the next part starts
};

class EventPause : public GameEvent {
public:
    static const u32 c_id = 0x31779023;

    bbool IsPaused() const { return m_paused; }

private:
    bbool m_paused;
};

// Asks where an object is. The first one that can answer does
class EventQueryPosition : public GameEvent {
public:
    static const u32 c_id = 0xB87B76E3;

    const StringId& GetName() const { return m_name; }
    bbool IsQuestion() const { return m_isQuestion; }
    bbool IsAnswered() const { return m_answered; }
    void SetPosition(const Vec3& x)
    {
        m_position = x;
        m_answered = 1;
    }
    void SetAngle(f32 x)
    {
        m_angle = x;
        m_answered = 1;
    }
    void SetScale(const Vec2& x)
    {
        m_scale = x;
        m_answered = 1;
    }

private:
    bbool m_isQuestion;
    bbool m_answered;
    Vec3 m_position;
    f32 m_angle;
    Vec2 m_scale;
    StringId m_name;  // of a part of the object
};

// Asks how an object is turned, or turns it
class EventUnk0A63C099 : public GameEvent {
public:
    static const u32 c_id = 0x0A63C099;

    bbool IsQuestion() const { return m_isQuestion; }
    const Matrix44& GetMatrix() const { return m_matrix; }
    void SetMatrix(const Matrix44& x)
    {
        m_matrix = x;
        m_answered = 1;
    }

private:
    bbool m_isQuestion;
    bbool m_answered;
    Matrix44 m_matrix;
};

// Changes the color or the alpha value of an object
class EventShow : public GameEvent {
public:
    static const u32 c_id = 0x06A5D850;

    EventShow()
        : m_alpha(1.0f), m_duration(0.0f), m_hasColor(0), m_hasAlpha(0), m_color(Color::White()), m_removeAfter(0), m_disableAfter(0)
    {
    }

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetAlpha() const { return m_alpha; }
    f32 GetDuration() const { return m_duration; }
    bbool HasColor() const { return m_hasColor; }
    const Color& GetColor() const { return m_color; }
    bbool HasAlpha() const { return m_hasAlpha; }
    bbool IsRemovedAfter() const { return m_removeAfter; }
    bbool IsDisabledAfter() const { return m_disableAfter; }
    void SetColor(const Color& x)
    {
        m_hasColor = 1;
        m_color = x;
    }
    void SetAlpha(f32 x)
    {
        m_hasAlpha = 1;
        m_alpha = x;
    }

private:
    f32 m_alpha;
    f32 m_duration;
    bbool m_hasColor;
    bbool m_hasAlpha;
    Color m_color;
    bbool m_removeAfter;
    bbool m_disableAfter;
};

// Something moves a fluid
class EventMoveFluid : public GameEvent {
public:
    static const u32 c_id = 0x1C166A64;

    const ObjectReference& GetObject() const { return m_object; }
    f32 GetUnk1C() const { return m_unk1C; }
    bbool IsStart() const { return m_isStart; }

private:
    u32 m_unk10;
    ObjectReference m_object;
    u32 m_unk18;
    f32 m_unk1C;
    u8 m_unk20[0x10];
    bbool m_isStart;
};

class EventPushFluid : public GameEvent {
public:
    static const u32 c_id = 0x932E5C13;

    const ObjectReference& GetObject() const { return m_object; }
    bbool IsStart() const { return m_isStart; }
    Vec2 GetPosition() const { return m_position; }
    f32 GetUnk20() const { return m_unk20; }
    f32 GetUnk24() const { return m_unk24; }
    f32 GetUnk28() const { return m_unk28; }
    u32 GetUnk2C() const { return m_unk2C; }
    u32 GetUnk30() const { return m_unk30; }

private:
    ObjectReference m_object;
    bbool m_isStart;
    Vec2 m_position;
    f32 m_unk20;
    f32 m_unk24;
    f32 m_unk28;
    u32 m_unk2C;
    u32 m_unk30;
};

class EventHitFluid : public GameEvent {
public:
    static const u32 c_id = 0xE76B0BD4;

    Vec2 GetPosition() const { return m_position; }
    f32 GetUnk18() const { return m_unk18; }
    f32 GetUnk1C() const { return m_unk1C; }
    u32 GetUnk20() const { return m_unk20; }

private:
    Vec2 m_position;
    f32 m_unk18;
    f32 m_unk1C;
    u32 m_unk20;
};

class EventEnterFluid : public GameEvent {
public:
    static const u32 c_id = 0xE4DC7879;

    bbool IsEntering() const { return m_isEntering; }
    const ObjectReference& GetObject() const { return m_object; }

private:
    bbool m_isEntering;
    ObjectReference m_object;
};

class EventDisableCollision : public GameEvent {
public:
    static const u32 c_id = 0xE02F4F4A;

    bbool IsDisabled() const { return m_disabled; }

private:
    bbool m_disabled;
};

}  // namespace engine

#endif  // ENGINE_GAME_EVENT_H
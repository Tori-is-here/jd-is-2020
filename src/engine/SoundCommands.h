#ifndef ENGINE_SOUND_COMMANDS_H
#define ENGINE_SOUND_COMMANDS_H

#include "AuxReverbParams.h"
#include "SoundCommand.h"
#include "SoundHandle.h"
#include "SoundSettings.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

// The names of the classes in this file are confirmed by their ids

class BusVolumeCommand : public SoundCommand {
public:
    static const u32 c_id = 0x7ACD5ABF;

    BusVolumeCommand() : m_time(0.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundCommand::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<BusVolumeCommand>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<StringId> m_buses;
    Volume m_volume;
    f32 m_time;
};

class BusFilterCommand : public SoundCommand {
public:
    static const u32 c_id = 0xB65D7B19;

    BusFilterCommand() : m_frequency(0.0f), m_type(SoundBus_Template::FilterType_None) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundCommand::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<BusFilterCommand>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<StringId> m_buses;
    f32 m_frequency;
    SoundBus_Template::FilterType m_type;
};

class BusPitchCommand : public SoundCommand {
public:
    static const u32 c_id = 0xC5569A5C;

    BusPitchCommand() : m_pitch(1.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundCommand::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<BusPitchCommand>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<StringId> m_buses;
    f32 m_pitch;
};

// Starts or stops a mix
class BusMixCommand : public SoundCommand {
public:
    static const u32 c_id = 0xA61DB3DB;

    BusMixCommand() : m_name(StringId::c_invalid), m_isStart(0) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundCommand::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return CreateObject<BusMixCommand>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    bbool m_isStart;
    BusMix m_mix;
};

// Starts or stops an echo
class AuxReverbCommand : public SoundCommand {
public:
    static const u32 c_id = 0xAC4D988E;

    AuxReverbCommand() : m_name(StringId::c_invalid), m_isStart(1), m_volume(0.0f), m_effect(-1), m_time(0.0f) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == SoundCommand::c_id;
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<AuxReverbCommand>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    bbool m_isStart;
    Vector<StringId> m_buses;
    f32 m_volume;
    u32 m_effect;  // of the hardware
    f32 m_time;
    AuxReverbParams m_params;
};

}  // namespace engine

#endif  // ENGINE_SOUND_COMMANDS_H

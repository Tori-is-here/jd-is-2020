#ifndef ENGINE_SOUND_SETTINGS_H
#define ENGINE_SOUND_SETTINGS_H

#include "SoundHandle.h"
#include "String8.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Serializer;
class SoundModifier;

// Sounds are played to buses, and those to other ones. Each has its own volume
// and effects. The names in this file are guesses, except for BusMix, which is
// in the name of an event

struct SoundBus_Template {
    enum FilterType {
        FilterType_LowPass,
        FilterType_BandPass,
        FilterType_None,
        FilterType_HighPass
    };

    static const char* GetTypeName() NEVER_INLINE { return NULL; }

    SoundBus_Template();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void UpdateId();
    f32 GetFrequency() const { return m_filterFrequency; }
    f32 GetQuality() const { return m_filterQuality; }
    FilterType GetFilterType() const { return m_filterType; }

    StringId m_id;
    String8 m_name;
    Vector<StringId> m_parents;  // only the first one is used
    Volume m_volume;
    FilterType m_filterType;
    f32 m_filterFrequency;
    f32 m_filterQuality;
    Vector<SoundModifier*> m_modifiers;
    u32 m_unk38;
};

// Changes several buses at once
struct BusMix {
    static const char* GetTypeName() NEVER_INLINE { return NULL; }

    BusMix();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The changes of a bus, or NULL
    const SoundBus_Template* FindBus(StringId id) const
    {
        for (u32 i = 0; i < m_buses.size(); ++i)
        {
            if (m_buses[i].m_id == id)
                return &m_buses[i];
        }
        return NULL;
    }
    SoundBus_Template GetBus(u32 i) const { return m_buses[i]; }
    f32 GetFadeInTime() const { return m_fadeInTime; }
    f32 GetFadeOutTime() const { return m_fadeOutTime; }

    StringId m_id;
    u32 m_priority;
    f32 m_duration;  // -1 for no end
    f32 m_fadeInTime;
    f32 m_fadeOutTime;
    Vector<SoundBus_Template> m_buses;
};

}  // namespace engine

#endif  // ENGINE_SOUND_SETTINGS_H

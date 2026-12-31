#ifndef ENGINE_SOUND_CONFIG_H
#define ENGINE_SOUND_CONFIG_H

#include "Engine.h"
#include "FadeCurves.h"
#include "GameEvent.h"
#include "Map.h"
#include "SoundCategories.h"
#include "SoundSettings.h"
#include "Template.h"

namespace engine {

// The settings of all sounds. The name is confirmed by the class's id
class SoundConfig_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x9BB5D070;

    // The name of a set of music, and what it is played to
    struct MusicSet {
        static const char* GetTypeName() NEVER_INLINE { return NULL; }

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        StringId m_name;
        StringId m_bus;
    };

    // A SoundPlayer
    struct Player {
        static const char* GetTypeName() NEVER_INLINE { return NULL; }

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        StringId m_name;
        u32 m_channelCount;
    };

    typedef Map<u32, const SoundBus_Template*> Buses;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    // Other files make them inline, but it isn't known how the game's sources
    // did that
#ifdef SOUND_CONFIG_OWN_CONSTRUCTOR
    SoundConfig_Template() NEVER_INLINE : m_resumeTime(0.0f), m_pauseTime(0.0f) {}
    virtual ~SoundConfig_Template();
#else
    SoundConfig_Template() : m_resumeTime(0.0f), m_pauseTime(0.0f) {}
    virtual ~SoundConfig_Template() {}
#endif
    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<SoundConfig_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);

    // The settings of a bus, or NULL
    const SoundBus_Template* FindBus(StringId id)
    {
        Buses::Iterator i = m_busesById.Find(id.Get());
        return i != m_busesById.GetEnd() ? i->m_second : NULL;
    }

    Vector<EventBusMix> m_mixes;
    Vector<EventBusFade> m_fades;
    Vector<FadeCurve_Template> m_curves;
    Vector<SoundBus_Template> m_buses;
    Vector<MusicSet> m_musicSets;
    Vector<Player> m_players;
    Vector<SoundCategory_Template> m_categories;
    Buses m_busesById;
    Vector<Path> m_unk9C;
    BusMix m_headphoneMix;
    f32 m_resumeTime;
    f32 m_pauseTime;
    Path m_unkD0;
    Path m_unkE8;
};

inline f32 SoundManager::GetPauseTime() const { return m_config ? m_config->m_pauseTime : 0.0f; }
inline f32 SoundManager::GetResumeTime() const { return m_config ? m_config->m_resumeTime : 0.0f; }

// The name of the mix that is used with headphones
extern String8 g_headphoneMixName;

}  // namespace engine

#endif  // ENGINE_SOUND_CONFIG_H

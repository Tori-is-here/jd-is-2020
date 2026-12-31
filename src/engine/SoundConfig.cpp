#define SOUND_CONFIG_OWN_CONSTRUCTOR
#include "SoundConfig.h"
#include "PathVector.h"
#include "Serializer.h"

namespace engine {

String8 g_headphoneMixName("SoundConfig_Template_HeadphoneMixName");

void SoundConfig_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

// The compiler reaches a limit here, after which it inlines one level only
#pragma inline_depth(5)
void SoundConfig_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_buses, flags);
    SerializeVector(serializer, m_categories, flags);
    serializer.SerializeF32(NULL, m_resumeTime);
    serializer.SerializeF32(NULL, m_pauseTime);
    SerializeMember(serializer, m_headphoneMix, flags);
    SerializeVector(serializer, m_musicSets, flags);
    SerializeVector(serializer, m_players, flags);
    serializer.SerializePath(NULL, m_unkD0);
    serializer.SerializePath(NULL, m_unkE8);
    SerializePaths(serializer, m_unk9C);
    SerializeVector(serializer, m_mixes, flags);
    SerializeVector(serializer, m_fades, flags);
    SerializeVector(serializer, m_curves, flags);
}
#pragma inline_depth(smart)

bbool SoundConfig_Template::Load(bbool unk)
{
    m_headphoneMix.m_id = StringId(g_headphoneMixName);
    for (Vector<SoundBus_Template>::Iterator i = m_buses.begin(); i != m_buses.end(); ++i)
    {
        const u32 id = i->m_id.GetValue();
        const u32& key = id;
        if (m_busesById.Find(key) != m_busesById.GetEnd())
            return 0;
        m_busesById[i->m_id.GetValue()] = &*i;
    }
    return 1;
}

SoundConfig_Template::~SoundConfig_Template() {}

}  // namespace engine

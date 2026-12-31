#ifndef ENGINE_SOUND_MODIFIER_H
#define ENGINE_SOUND_MODIFIER_H

#include "ObjectFactory.h"
#include "SoundFilter.h"

namespace engine {

class SoundInstance;

// Changes how a sound is played, such as its volume or its pitch. The name is
// confirmed by the class's id
class SoundModifier : public FactoryObject {
public:
    static const u32 c_id = 0x73500C15;

    static const char* GetTypeName() NEVER_INLINE { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const { return c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags) {}
    // The volume and the pitch are multiplied by these
    virtual f32 GetVolume(const SoundInstance* sound) { return 1.0f; }
    virtual f32 GetPitch(const SoundInstance* sound) { return 1.0f; }
    // From -1 for the left to 1 for the right
    virtual f32 GetPan(const SoundInstance* sound) { return 0.0f; }
    virtual SoundFilter GetFilter(const SoundInstance* sound) { return SoundFilter(); }
    virtual bbool Unk30() { return 0; }
    virtual bbool HasFilter() { return 0; }
    virtual void Load() {}
};

inline const char* SoundModifier::GetName() { return NULL; }

}  // namespace engine

#endif  // ENGINE_SOUND_MODIFIER_H

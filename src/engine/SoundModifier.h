#ifndef ENGINE_SOUND_MODIFIER_H
#define ENGINE_SOUND_MODIFIER_H

#include "ObjectFactory.h"

namespace engine {

// Changes how a sound is played, such as its volume or its pitch
class SoundModifier_Template : public FactoryObject {
public:
    static const char* GetTypeName() NEVER_INLINE;
    static const char* GetName() NEVER_INLINE;

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;

    virtual void Unk1C();
    virtual void Unk20();
    virtual void Unk24();
    virtual void Unk28();
    virtual void Unk2C();
    virtual void Unk30();
    virtual void Unk34();
    virtual void Load();
};

inline const char* SoundModifier_Template::GetName() { return NULL; }

}  // namespace engine

#endif  // ENGINE_SOUND_MODIFIER_H

#ifndef ENGINE_SOUND_COMMAND_H
#define ENGINE_SOUND_COMMAND_H

#include "ObjectFactory.h"

namespace engine {

// Something that the sound engine does later. The name is confirmed by the
// class's id
class SoundCommand : public FactoryObject {
public:
    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
};

}  // namespace engine

#endif  // ENGINE_SOUND_COMMAND_H

#ifndef ENGINE_SOUND_COMMAND_H
#define ENGINE_SOUND_COMMAND_H

#include "ObjectFactory.h"

namespace engine {

// Something that the sound engine does later. The name is confirmed by the
// class's id
class SoundCommand : public FactoryObject {
public:
    static const u32 c_id = 0x6BB2DD61;

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual u32 GetClassId() const;
    virtual void* Create() const { return new (MemoryId_Serializer) SoundCommand; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags) {}
};

}  // namespace engine

#endif  // ENGINE_SOUND_COMMAND_H

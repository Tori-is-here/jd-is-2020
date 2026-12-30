#ifndef ENGINE_SPAWN_ACTOR_CLIP_H
#define ENGINE_SPAWN_ACTOR_CLIP_H

#include "Clip.h"

namespace engine {

// Makes an actor
class SpawnActorClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0xB13D5036;

    // Whether it makes the actor with the name in the tape
    bbool IsActor(const String8& tape, const String8& name) const;
    void Refresh();

    const ObjectReference& GetActor() const { return m_actor; }

private:
    ObjectReference m_actor;
    u32 m_unk14;
    u32 m_unk18;
};

}  // namespace engine

#endif  // ENGINE_SPAWN_ACTOR_CLIP_H

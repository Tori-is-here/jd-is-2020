#ifndef ENGINE_TAPE_CASE_COMPONENT_H
#define ENGINE_TAPE_CASE_COMPONENT_H

#include "ActorComponent.h"
#include "StringId.h"

namespace engine {

// Has tapes that can be played by their names. The name of the class is known
class TapeCase_Component : public ActorComponent {
public:
    static const u32 c_id = 0x231F27DE;

    void Play(const StringId& label);
    void Stop(const StringId& label);
};

}  // namespace engine

#endif  // ENGINE_TAPE_CASE_COMPONENT_H

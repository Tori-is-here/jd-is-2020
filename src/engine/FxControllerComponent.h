#ifndef ENGINE_FX_CONTROLLER_COMPONENT_H
#define ENGINE_FX_CONTROLLER_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

struct FxEffect;

// Starts the effects of an actor together with its sounds
class FXControllerComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x0E355C68;

    const Vector<FxEffect>& GetEffects() const { return m_effects; }

private:
    Vector<FxEffect> m_effects;
};

}  // namespace engine

#endif  // ENGINE_FX_CONTROLLER_COMPONENT_H

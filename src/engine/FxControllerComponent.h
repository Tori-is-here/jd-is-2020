#ifndef ENGINE_FX_CONTROLLER_COMPONENT_H
#define ENGINE_FX_CONTROLLER_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

// Starts the effects of an actor together with its sounds
class FXControllerComponent : public ActorComponent {
public:
    static const u32 c_id = 0x8D4FFFB6;

    void Play(const StringId& name);
    void Stop(const StringId& name, bbool isImmediate);
};

class FXControllerComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x0E355C68;

    // From its own to the default
    const Vector<StringId>& GetFeedbackNames() const { return m_feedbackNames; }

private:
    Vector<StringId> m_feedbackNames;
};

}  // namespace engine

#endif  // ENGINE_FX_CONTROLLER_COMPONENT_H

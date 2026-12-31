#ifndef ENGINE_UI_COMPONENT_H
#define ENGINE_UI_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

// The part of an actor that belongs to the user interface
class UIComponent : public ActorComponent {
public:
    static const u32 c_id = 0x850E4705;

    UIComponent* GetUnk18() const { return m_unk18; }

private:
    u8 m_unk10[8];
    UIComponent* m_unk18;
};

}  // namespace engine

#endif  // ENGINE_UI_COMPONENT_H

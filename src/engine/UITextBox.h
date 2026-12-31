#ifndef ENGINE_UI_TEXT_BOX_H
#define ENGINE_UI_TEXT_BOX_H

#include "ActorComponent.h"
#include "Color.h"

namespace engine {

struct LocalisationId;

// Shows a text. The name of the class is known
class UITextBox : public ActorComponent {
public:
    static const u32 c_id = 0xD10CBEED;

    void SetColor(Color color);
    void SetAlpha(f32 alpha);
    void SetText(const LocalisationId& text);

    const Color& GetColor() const { return m_color; }

private:
    u8 m_unk10[0x80];
    Color m_color;
};

}  // namespace engine

#endif  // ENGINE_UI_TEXT_BOX_H

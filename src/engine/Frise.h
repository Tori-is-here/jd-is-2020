#ifndef ENGINE_FRISE_H
#define ENGINE_FRISE_H

#include "Color.h"
#include "Pickable.h"

namespace engine {

// A strip of pictures along a line, such as the ground. The name of the class is
// known
class Frise : public Pickable {
public:
    static const u32 c_id = 0x99BA2AA8;

    void SetColor(const Color& color);
    void SetAlpha(f32 alpha);

    Color GetColor() const { return m_color; }

private:
    u8 m_unk[0xE8 - sizeof(Pickable)];
    Color m_color;
};

}  // namespace engine

#endif  // ENGINE_FRISE_H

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

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Pickable::IsClassId(id);
    }

    static const char* GetTypeName() NEVER_INLINE { return GetObjectName(); }
    static const char* GetObjectName();

    Frise();
    // The destructor is the compiler's own. It also destroys members that aren't
    // known here yet

    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void LoadTemplate();

    static void Unk277F48(const Vector<Frise*>& frises);
    void Unk26F6E0();
    void Unk26F754();
    void SetColor(const Color& color);
    void SetAlpha(f32 alpha);

    Color GetColor() const { return m_color; }

private:
    u8 m_unk[0xE8 - sizeof(Pickable)];
    Color m_color;
    u8 m_unkF8[0x14C - 0xF8];
    Path m_unk14C;
    u8 m_unk164[0x2B4 - 0x164];
    Vector<u32> m_unk2B4;
};

}  // namespace engine

#endif  // ENGINE_FRISE_H

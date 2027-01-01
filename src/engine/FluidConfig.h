#ifndef ENGINE_FLUID_CONFIG_H
#define ENGINE_FLUID_CONFIG_H

#include "Color.h"
#include "Path.h"

namespace engine {

class Serializer;
class GameMaterial;

// How a part of a fluid is drawn
struct FluidPartConfig {
    FluidPartConfig()
        : m_unk0(3.4028235e38f), m_color(1.0f, 1.0f, 1.0f, 1.0f), m_unk44(NULL), m_unk48(NULL), m_unk4C(-1000.0f), m_unk50(1.0f),
          m_unk54(0), m_unk58(0), m_hasUnk60(0), m_unk60(-3.4028235e38f)
    {
    }

    static const char* GetTypeName() { return MakeTypeName(); }
    static const char* MakeTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 m_unk0;
    Color m_color;
    Path m_unk14;
    Path m_unk2C;
    GameMaterial* m_unk44;
    GameMaterial* m_unk48;
    f32 m_unk4C;
    f32 m_unk50;
    u32 m_unk54;
    bbool m_unk58;
    bbool m_hasUnk60;
    f32 m_unk60;
    StringId m_unk64[2];
};

}  // namespace engine

#endif  // ENGINE_FLUID_CONFIG_H

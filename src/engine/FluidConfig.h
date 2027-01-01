#ifndef ENGINE_FLUID_CONFIG_H
#define ENGINE_FLUID_CONFIG_H

#include "Path.h"

namespace engine {

class SharedTemplate;

// How a part of a fluid is drawn
struct FluidPartConfig {
    f32 m_unk0;
    f32 m_unk4;
    f32 m_unk8;
    f32 m_unkC;
    f32 m_unk10;
    Path m_unk14;
    Path m_unk2C;
    SharedTemplate* m_unk44;
    SharedTemplate* m_unk48;
    f32 m_unk4C;
    f32 m_unk50;
    u32 m_unk54;
    u32 m_unk58;
    u32 m_unk5C;
    f32 m_unk60;
    u32 m_unk64;
    u32 m_unk68;
};

}  // namespace engine

#endif  // ENGINE_FLUID_CONFIG_H

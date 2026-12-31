#ifndef ENGINE_RESOURCE_SET_H
#define ENGINE_RESOURCE_SET_H

#include "EngineTypes.h"

namespace engine {

// The resources that an object uses. The name is a guess
struct ResourceSet {
    ResourceSet();
    ~ResourceSet();

    u32 m_id;
    u8 m_unk4[0x14];
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_SET_H

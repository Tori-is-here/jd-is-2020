#include "Serializer.h"

namespace engine {

void MemoryPosition::Align(u32 alignment)
{
    u32 rest = m_position % alignment;
    if (rest)
        m_position += alignment - rest;
}

}  // namespace engine

#include "SoundHandle.h"

namespace engine {

u32 SoundHandle::s_next = 1;

SoundHandle SoundHandle::GetNew()
{
    SoundHandle handle(s_next);
    ++s_next;
    if (s_next > 0xFFFFFFF0)
        s_next = 1;
    return handle;
}

}  // namespace engine

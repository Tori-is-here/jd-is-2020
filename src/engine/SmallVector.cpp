#include "SmallVector.h"

namespace engine {

s32 FindValue(u32 x, const u32* data, u32 size, u32& last)
{
    if (last < size && data[last] == x)
        return last;
    const u32* p = data;
    const u32* end = data + size;
    for (; p < end; ++p)
    {
        if (x == *p)
        {
            last = p - data;
            return last;
        }
    }
    return -1;
}

}  // namespace engine

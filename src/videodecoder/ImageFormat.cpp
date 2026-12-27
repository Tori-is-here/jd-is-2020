#include "Frame.h"

namespace videodecoder {

extern const ImageFormat g_noImageFormat = {0};

bool operator!=(const ImageFormat& a, const ImageFormat& b)
{
    for (int i = 0; i < 4; ++i)
    {
        if (a.m_planes[i].m_width != b.m_planes[i].m_width || a.m_planes[i].m_height != b.m_planes[i].m_height ||
            a.m_planes[i].m_stride != b.m_planes[i].m_stride)
            return true;
    }
    return false;
}

}  // namespace videodecoder

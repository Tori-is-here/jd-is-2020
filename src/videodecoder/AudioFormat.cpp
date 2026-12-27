#include "Frame.h"

namespace videodecoder {

extern const AudioFormat g_noAudioFormat = {0, 0, 0};

bool operator!=(const AudioFormat& a, const AudioFormat& b)
{
    if (a.m_present != b.m_present || a.m_channels != b.m_channels || a.m_sampleRate != b.m_sampleRate)
        return true;
    return false;
}

}  // namespace videodecoder

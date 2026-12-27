#include "InStreamCreator_MPD.h"
#include "InStream_MPD.h"
#include "Memory.h"

namespace videodecoder {







InStream* InStreamCreator_MPD::Create()
{
    return new (Alloc(sizeof(InStream_MPD), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_VideoClip)) InStream_MPD(m_mpd, this);
}

}  // namespace videodecoder

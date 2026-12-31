#include "MusicVoices.h"

namespace engine {

bbool MusicVoices::Add(Voice* voice, f32 volume, bbool unk)
{
    voice->SetVolume(volume);
    voice->Unk1C(1);
    if (m_unk420 > 0.0f)
    {
        voice->Synchronize(reinterpret_cast<s32>(this));
        m_queue.Add(Entry(voice, unk));
        return 1;
    }
    return 0;
}

}  // namespace engine

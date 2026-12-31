#ifndef ENGINE_SOUND_FILTER_H
#define ENGINE_SOUND_FILTER_H

#include "EngineTypes.h"

namespace engine {

// Lets only a part of the frequencies pass. The names are guesses
class SoundFilter {
public:
    enum Type {
        Type_None,
        Type_LowPass,
        Type_BandPass,
        Type_HighPass
    };

    SoundFilter();
    SoundFilter(Type type, f32 frequency, f32 quality);

private:
    u8 m_unk0[0x18];
};

}  // namespace engine

#endif  // ENGINE_SOUND_FILTER_H

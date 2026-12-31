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
    SoundFilter(const SoundFilter& x);

    SoundFilter& operator=(const SoundFilter& x);

    // Whether less of the sound passes
    bbool operator<(const SoundFilter& x) const;

private:
    Type m_type;
    u8 m_unk4[0x14];
};

}  // namespace engine

#endif  // ENGINE_SOUND_FILTER_H

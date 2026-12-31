#ifndef ENGINE_SOUND_CHANNEL_H
#define ENGINE_SOUND_CHANNEL_H

#include "EngineTypes.h"

namespace engine {

class SoundComponent;

// What kind of sound it is. The names are guesses
enum SoundChannel {
    SoundChannel_Unk0,
    SoundChannel_Unk1,
    SoundChannel_Unk2,
    SoundChannel_Unk3,
    SoundChannel_Unk4,
    SoundChannel_Unk5,
    SoundChannel_Unk6,
    SoundChannel_Unk7,
    SoundChannel_Unk8,
    SoundChannel_None
};

// Replaces channels
class SoundChannelMap {
public:
    // The same channel if it isn't replaced
    SoundChannel Get(SoundChannel channel) const;
};

// The flag of the channel. The other parameters aren't used
u32 GetChannelFlag(SoundChannel channel, SoundComponent* component, const char* path);

}  // namespace engine

#endif  // ENGINE_SOUND_CHANNEL_H

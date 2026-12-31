#ifndef ENGINE_MUSIC_VOICES_H
#define ENGINE_MUSIC_VOICES_H

#include "Atomic.h"
#include "SoundInstance.h"

namespace engine {

// The voices that start together with the music. The names are guesses
class MusicVoices {
public:
    // Whether it could be added
    bbool Add(Voice* voice, f32 volume, bbool unk);

private:
    struct Entry {
        Entry(Voice* voice, bbool unk)
        {
            m_unk4 = unk;
            m_voice = voice;
        }

        Voice* m_voice;
        bbool m_unk4;
    };

    AtomicQueue<Entry> m_queue;
    u8 m_unk14[0x40C];
    f32 m_unk420;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_VOICES_H

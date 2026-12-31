#ifndef ENGINE_SOUND_THREAD_H
#define ENGINE_SOUND_THREAD_H

#include "EngineTypes.h"

namespace engine {

// Something that the thread of the sound calls. The names are guesses
class SoundProcess {
public:
    virtual ~SoundProcess() {}
    virtual void Process() = 0;
};

class SoundThread {
public:
    static SoundThread* Get();

    void Add(SoundProcess* x);
    void Remove(SoundProcess* x);
};

}  // namespace engine

#endif  // ENGINE_SOUND_THREAD_H

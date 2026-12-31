#ifndef ENGINE_SOUND_INSTANCES_H
#define ENGINE_SOUND_INSTANCES_H

#include "Map.h"
#include "SoundInstance.h"

namespace engine {

class StreamInstance;

// Has all sounds that are played. The names are guesses
class SoundInstances {
public:
    SoundInstances(u32 voiceCount);
    ~SoundInstances();

    void Cancel(const SoundHandle& handle);
    void Clear();
    SoundHandle Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 offset);
    SoundHandle PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk);
    void Update(f32 seconds);
    // The sound, or NULL
    SoundInstance* Find(const SoundHandle& handle);

private:
    typedef Map<SoundHandle, SoundInstance*> Instances;

    void Remove(Instances::Iterator i) NEVER_INLINE;
    void Remove(SoundInstance* x) NEVER_INLINE;
    SoundInstance* TakeVoice(u32 unk);
    StreamInstance* MakeMusic();
    StreamInstance* MakeStream();

    u32 m_voiceCount;
    Instances m_instances;
    Vector<VoiceInstance*> m_free;
    Vector<SoundInstance*> m_closing;
};

}  // namespace engine

#endif  // ENGINE_SOUND_INSTANCES_H

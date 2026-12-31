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

// The thread waits while this exists
class SoundLock {
public:
    SoundLock();
    ~SoundLock();
};

// A thread of the sound
class SoundWorker {
public:
    enum Id {
        Id_1000 = 0x1000,
        Id_1001,
        Id_1002
    };

    virtual ~SoundWorker();
    virtual void Init() = 0;
    virtual void Update() = 0;
    virtual void Shutdown() = 0;

    void Run();
    u32 GetId() const { return m_id; }

private:
    u32 m_unk4;
    u32 m_id;
};

// Whether the thread could be made
bbool StartSoundWorker(SoundWorker* worker);

class SoundThread {
public:
    static SoundThread* Get();

    void Add(SoundProcess* x);
    void Remove(SoundProcess* x);
    // Waits until it has stopped
    void Stop();
};

}  // namespace engine

#endif  // ENGINE_SOUND_THREAD_H

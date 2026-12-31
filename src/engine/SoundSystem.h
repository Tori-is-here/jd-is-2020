#ifndef ENGINE_SOUND_SYSTEM_H
#define ENGINE_SOUND_SYSTEM_H

#include "SoundPlatform.h"

namespace engine {

class SoundReader;

// The names in this file are guesses

// Makes what sound files are read and written with
class SoundReaderFactory {
public:
    virtual ~SoundReaderFactory() {}
    virtual SoundReader* CreateFileReader() = 0;
    virtual SoundReader* CreateFileWriter() = 0;
};

struct SoundEngineParams {
    SoundEngineParams();

    bool m_isMono;
    void* m_memory;
};

class SoundEngine {
public:
    SoundEngine(SoundHost* host, f32 unk, f32 unk2);
    ~SoundEngine();

    void Init(u32 unk);
    void Start(const SoundEngineParams& params);
    void Stop();
};

struct SoundSystemParams {
    void* m_memory;
};

// Connects the sound engine with the game
class SoundSystem : public Singleton<SoundSystem>, public SoundReaderFactory {
public:
    SoundSystem();
    virtual ~SoundSystem();
    virtual SoundReader* CreateFileReader();
    virtual SoundReader* CreateFileWriter();

    void Start(const SoundSystemParams& params);
    void Stop();
    // Does nothing in this version of the game
    void Update() NEVER_INLINE;

private:
    SoundPlatform m_platform;
    SoundEngine* m_engine;
};

inline void SoundSystem::Update() {}

}  // namespace engine

#endif  // ENGINE_SOUND_SYSTEM_H

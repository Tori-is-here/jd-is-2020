#include "SoundSystem.h"
#include "Atomic.h"
#include "SoundFile.h"
#include "SystemAdapter.h"
#include "WiiVoice.h"

namespace engine {

SoundSystem::SoundSystem() : m_engine(NULL)
{
    m_engine = new (MemoryId_Sound) SoundEngine(&m_platform, 0.5f, 0.5f);
    m_engine->Init(9);
    SoundOutput::Get()->m_readerFactory = this;
}

SoundSystem::~SoundSystem()
{
    if (m_engine)
        delete m_engine;
    m_engine = NULL;
}

void SoundSystem::Start(const SoundSystemParams& params)
{
    SoundEngineParams engineParams;
    engineParams.m_isMono = static_cast<WiiSystemAdapter*>(Singleton<SystemAdapter>::s_instance)->GetSoundMode() == WiiSystemAdapter::SoundMode_Mono;
    engineParams.m_memory = params.m_memory;
    m_engine->Start(engineParams);
}

void SoundSystem::Stop() { m_engine->Stop(); }

SoundReader* SoundSystem::CreateFileReader() { return new (AllocateSound(sizeof(SoundFileReader), 0)) SoundFileReader; }

SoundReader* SoundSystem::CreateFileWriter() { return new (AllocateSound(sizeof(SoundFileWriter), 0)) SoundFileWriter; }

}  // namespace engine

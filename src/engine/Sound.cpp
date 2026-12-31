#include "Sound.h"
#include "Engine.h"

namespace engine {

Sound::Sound(const Path& path) : Resource(path), m_soundFile(NULL), m_channelCount(0), m_unk5C(0) {}

void Sound::UnloadData()
{
    if (!g_engine.m_config || g_engine.m_config->m_soundFree)
    {
        delete m_soundFile;
        m_soundFile = NULL;
        m_unk5C = 0;
    }
}

bbool Sound::Load()
{
    if (!GetSound()->m_isReady)
        return 1;
    if (!GetSoundAdapter())
        return 0;
    SoundFileReader reader;
    if (!reader.Open(m_file))
        return 0;
    u32 kind = c_soundMemoryKind;
    SoundFile* file = new (MemoryId_Sound) SoundFile(kind);
    if (!file->Load(reader))
    {
        delete file;
        return 0;
    }
    const WaveFormat* format = static_cast<const WaveFormat*>(file->GetHeader(c_formatPart));
    if (!format)
    {
        delete file;
        return 0;
    }
    m_channelCount = format->m_channelCount;
    m_soundFile = file;
    return 1;
}

}  // namespace engine

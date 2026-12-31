#include "Engine.h"
#include "MusicTrackStarts.h"
#include "SoundResource.h"
#include "WiiVoice.h"

namespace engine {

static inline TextureReference GetReference(const Path& path)
{
    Resources* resources = GetResources();
    return resources->GetReference(ResourceType_MusicTrack, path);
}

MusicTrackStart::MusicTrackStart(const MusicTrackData* data, const TapeBeat start)
    : m_trackData(data), m_start(start), m_memory(NULL), m_isLoaded(0), m_userCount(0), m_size(0)
{
    m_file = GetReference(data->GetPath());
    if (m_file.IsValid())
        GetResources()->StartLoading(m_file);
    m_memory = new (MemoryId_Sound) SoundMemory;
    m_memory->Allocate(SoundOutput::Get()->GetBufferSize(2, 2), c_soundMemoryKind, 1);
}

MusicTrackStart::~MusicTrackStart()
{
    GetResources()->StopLoading(m_file);
    GetResources()->ReleaseReference(m_file);
    Clear();
    delete m_memory;
}

bbool MusicTrackStart::IsFileLoaded() { return GetFile()->IsLoaded(); }

void MusicTrackStart::Clear()
{
    m_isLoaded = 0;
    m_memory->Free();
    m_start = 0;
}

u64 MusicTrackStart::GetPosition()
{
    const MusicTrack& track = m_trackData->GetTrack();
    SoundResource* file = GetFile();
    u32 sample = track.GetSample(Beat(m_start.GetValue()));
    u32 position = file->GetFile()->GetSize(sample * 2 / 3);
    return position + file->GetFile()->GetDataStart();
}

void MusicTrackStart::AddUser() { ++m_userCount; }

void MusicTrackStart::RemoveUser() { --m_userCount; }

}  // namespace engine

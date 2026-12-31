#ifndef ENGINE_MUSIC_TRACK_STARTS_H
#define ENGINE_MUSIC_TRACK_STARTS_H

#include "MusicTrackData.h"
#include "SoundFile.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class SoundReadRequest;
class SoundReadThread;
class SoundResource;

// The names in this file are guesses

// The start of a track's sound data, which is kept in memory so that it can be
// played at once
class MusicTrackStart {
public:
    MusicTrackStart(const MusicTrackData* data, TapeBeat start);
    ~MusicTrackStart();

    // Forgets the data
    void Clear();
    bbool IsFileLoaded();
    // Where the data is in the file
    u64 GetPosition();
    void AddUser();
    void RemoveUser();

    bbool IsLoaded() const { return m_isLoaded; }
    u64 GetSize() const { return m_size; }
    const u8* GetData() const { return static_cast<const u8*>(m_memory->GetData()); }

    void SetLoaded(bbool x) { m_isLoaded = x; }
    void SetSize(u64 x) { m_size = x; }
    u32 GetUserCount() const { return m_userCount; }
    const MusicTrackData* GetTrackData() const { return m_trackData; }
    TapeBeat GetStart() const { return m_start; }
    SoundMemory* GetMemory() const { return m_memory; }

private:
    SoundResource* GetFile() const { return reinterpret_cast<SoundResource*>(m_file.Get()); }

    TextureReference m_file;
    const MusicTrackData* m_trackData;
    TapeBeat m_start;
    SoundMemory* m_memory;
    bbool m_isLoaded;
    u32 m_userCount;
    u64 m_size;
};

class MusicTrackStarts {
public:
    MusicTrackStarts();
    ~MusicTrackStarts();

    void Init();
    void Update();
    MusicTrackStart* Add(const MusicTrackData* data, TapeBeat start);
    void Remove(MusicTrackStart* x);
    // The one for this position in the file, or NULL
    MusicTrackStart* Find(const MusicTrackData* data, u32 position);

private:
    Vector<MusicTrackStart*> m_starts;
    u32 m_unkC;
    SoundFileReader m_reader;
    SoundReadThread* m_thread;
    SoundReadRequest* m_reading;
    SoundReadRequest* m_closing;
    MusicTrackStart* m_loading;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_STARTS_H

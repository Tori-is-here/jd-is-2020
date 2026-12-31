#ifndef ENGINE_MUSIC_TRACK_STARTS_H
#define ENGINE_MUSIC_TRACK_STARTS_H

#include "MusicTrackData.h"
#include "SoundFile.h"
#include "TextureReference.h"
#include "Vector.h"

namespace engine {

class SoundReadThread;

// The names in this file are guesses

// The start of a track's sound data, which is kept in memory so that it can be
// played at once
class MusicTrackStart {
public:
    MusicTrackStart(const MusicTrackData* data, TapeBeat start);
    ~MusicTrackStart();

    bbool IsLoaded() const { return m_isLoaded; }
    u64 GetSize() const { return m_size; }
    const u8* GetData() const { return static_cast<const u8*>(m_memory->GetData()); }

private:
    TextureReference m_file;
    const MusicTrackData* m_data;
    s32 m_start;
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
    void* m_opening;
    void* m_closing;
    MusicTrackStart* m_loading;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_STARTS_H

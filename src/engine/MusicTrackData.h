#ifndef ENGINE_MUSIC_TRACK_DATA_H
#define ENGINE_MUSIC_TRACK_DATA_H

#include "Beat.h"
#include "ObjectFactory.h"
#include "Path.h"

namespace engine {

// The beats of a song's music. The name is a guess
class MusicTrack {
public:
    // In seconds
    f32 GetTime(Beat beat) const;
    // From where the video starts
    f32 GetVideoTime(Beat beat) const;

private:
    u8 m_unk0[0x5C];
};

// What the game knows about the music of a song
class MusicTrackData : public FactoryObject {
public:
    static const u32 c_id = 0xFA393874;

    static const char* GetTypeName();

    MusicTrackData();
    virtual ~MusicTrackData();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

    const MusicTrack& GetTrack() const { return m_track; }
    const Path& GetPath() const { return m_path; }

private:
    MusicTrack m_track;
    Path m_path;
    u32 m_unk78;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_DATA_H

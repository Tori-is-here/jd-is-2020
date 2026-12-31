#ifndef ENGINE_MUSIC_TRACK_DATA_H
#define ENGINE_MUSIC_TRACK_DATA_H

#include "Beat.h"
#include "ObjectFactory.h"
#include "Path.h"
#include "String8.h"
#include "Vector.h"

namespace engine {

// The names of the curves are ids. The name of the class is a guess
class FadeCurveId {
public:
    FadeCurveId() : m_value(0) {}
    FadeCurveId(s32 x) : m_value(x) {}
    FadeCurveId(const FadeCurveId& x) : m_value(x.m_value) {}

    bbool operator<(const FadeCurveId& x) const { return m_value < x.m_value; }

private:
    s32 m_value;
};

// A bar of the music. The names are guesses
struct MusicBar {
    s32 m_start;
    s32 m_length;  // in beats
    f32 m_speed;
    u32 m_index;

    MusicBar() {}
    MusicBar(const MusicBar& x) : m_start(x.m_start), m_length(x.m_length), m_speed(x.m_speed), m_index(x.m_index) {}
};

// The beats of a song's music. The name is a guess
class MusicTrack {
public:
    // From where on bars have this many beats
    struct Signature {
        Signature() : m_beat(0) {}
        Signature(const Signature& x) : m_beat(x.m_beat), m_beatsPerBar(x.m_beatsPerBar) {}

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        TapeBeat m_beat;
        u32 m_beatsPerBar;
    };

    // What a part of the music is
    struct Section {
        Section() : m_beat(0) {}

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        TapeBeat m_beat;  // where it starts
        u32 m_type;
        String8 m_comment;
    };

    MusicTrack();

    // How the volume changes at the start and the end
    struct Fade {
        TapeBeat m_length;
        FadeCurveId m_curve;
    };

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // In samples
    s32 GetSample(Beat beat) const;
    s32 GetSample(TapeBeat beat) const;
    f32 GetBeat(s32 sample) const NEVER_INLINE;
    // At this time in seconds
    Beat GetBeatAt(f32 time) const;
    TapeBeat GetLength() const;
    // The first and last beat of the song
    TapeBeat GetStartBeat() const;
    TapeBeat GetEndBeat() const;
    // From where to where the music can be heard
    TapeBeat GetStart() const;
    TapeBeat GetEnd() const;

    bool HasFadeIn() const { return m_hasFadeInStart; }
    bool HasFadeOut() const { return m_hasFadeOutEnd; }
    const Fade& GetFadeIn() const { return m_fadeIn; }
    const Fade& GetFadeOut() const { return m_fadeOut; }
    // In seconds
    f32 GetTime(Beat beat) const;
    // From where the video starts
    f32 GetVideoTime(Beat beat) const;
    MusicBar GetBar(TapeBeat beat) const;

private:
    // In samples, on average between these two beats
    u32 GetBeatLength(u32 first, u32 last) const;
    s32 GetSampleAt(f32 beat) const;
    void SerializeUnk50(Serializer& serializer);

    Vector<u32> m_beats;  // where they are, in samples
    Vector<Signature> m_signatures;
    Vector<Section> m_sections;
    TapeBeat m_startBeat;
    TapeBeat m_endBeat;
    TapeBeat m_fadeInStart;
    bool m_hasFadeInStart;
    TapeBeat m_fadeOutEnd;
    bool m_hasFadeOutEnd;
    f32 m_videoStart;  // in seconds
    Fade m_fadeIn;
    Fade m_fadeOut;
    Vector<TapeBeat> m_unk50;
};

// What the game knows about the music of a song
class MusicTrackData : public FactoryObject {
public:
    static const u32 c_id = 0xFA393874;

    static const char* GetTypeName();

    MusicTrackData();
    virtual ~MusicTrackData();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MusicTrackData; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const MusicTrack& GetTrack() const { return m_track; }
    const Path& GetPath() const { return m_path; }
    f32 GetVolume() const { return m_volume; }

    MusicTrack m_track;

private:
    Path m_path;
    f32 m_volume;  // in decibels
};

}  // namespace engine

#endif  // ENGINE_MUSIC_TRACK_DATA_H

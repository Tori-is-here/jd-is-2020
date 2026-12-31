#include "MusicTrackData.h"
#include "Serializer.h"
#include "math.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

static inline void SerializeBeat(Serializer& serializer, TapeBeat& x) { serializer.SerializeS32(NULL, reinterpret_cast<s32&>(x)); }

static inline void SerializeCurve(Serializer& serializer, FadeCurveId& x)
{
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(x));
    DescribeValue(serializer, 0);
    DescribeValue(serializer, 1);
    DescribeValue(serializer, 2);
    DescribeValue(serializer, 3);
    DescribeValue(serializer, 4);
    DescribeValue(serializer, 5);
    DescribeValue(serializer, 6);
    DescribeValue(serializer, 7);
    DescribeValue(serializer, 8);
    DescribeValue(serializer, 9);
    DescribeValue(serializer, 10);
    serializer.EndEnum();
}

inline void MusicTrack::Signature::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeBeat(serializer, m_beat);
        serializer.SerializeU32(NULL, m_beatsPerBar);
        serializer.EndObject();
    }
}

inline const char* MusicTrack::Signature::GetTypeName() { return NULL; }

inline const char* MusicTrack::Section::GetTypeName() { return NULL; }

void MusicTrack::Section::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeBeat(serializer, m_beat);
    serializer.BeginEnum(NULL, m_type);
    DescribeValue(serializer, 0);
    DescribeValue(serializer, 1);
    DescribeValue(serializer, 2);
    DescribeValue(serializer, 3);
    DescribeValue(serializer, 4);
    DescribeValue(serializer, 5);
    DescribeValue(serializer, 7);
    DescribeValue(serializer, 6);
    DescribeValue(serializer, 8);
    DescribeValue(serializer, 9);
    DescribeValue(serializer, 10);
    DescribeValue(serializer, 11);
    DescribeValue(serializer, 12);
    serializer.EndEnum();
    serializer.SerializeString(NULL, m_comment);
}

inline void MusicTrack::Section::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTrack::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTrack::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeNumbers(serializer, m_beats);
    SerializeVector(serializer, m_signatures, flags);
    SerializeVector(serializer, m_sections, flags);
    SerializeBeat(serializer, m_startBeat);
    SerializeBeat(serializer, m_endBeat);
    SerializeBeat(serializer, m_fadeInStart);
    serializer.Unk60(NULL, reinterpret_cast<u8&>(m_hasFadeInStart));
    SerializeBeat(serializer, m_fadeOutEnd);
    serializer.Unk60(NULL, reinterpret_cast<u8&>(m_hasFadeOutEnd));
    serializer.SerializeF32(NULL, m_videoStart);
    SerializeBeat(serializer, m_fadeIn.m_length);
    SerializeCurve(serializer, m_fadeIn.m_curve);
    SerializeBeat(serializer, m_fadeOut.m_length);
    SerializeCurve(serializer, m_fadeOut.m_curve);
    SerializeUnk50(serializer);
}

MusicTrack::MusicTrack() : m_hasFadeInStart(0), m_hasFadeOutEnd(0), m_videoStart(0.0f) {}

f32 MusicTrack::GetBeat(s32 sample) const
{
    if (sample < 0)
    {
        u32 length = GetBeatLength(0, 4);
        return f32(sample) / f32(length);
    }
    if (sample >= s32(m_beats[m_beats.size() - 1]))
    {
        u32 length = GetBeatLength(m_beats.size() - 5, m_beats.size() - 1);
        s32 rest = sample - m_beats[m_beats.size() - 1];
        return f32(rest) / f32(length) + f32(m_beats.size() - 1);
    }
    u32 i = 0;
    while (m_beats[i + 1] <= u32(sample))
        ++i;
    f32 beat = i;
    f32 start = m_beats[i];
    f32 end = m_beats[i + 1];
    beat += (f32(sample) - start) / (end - start);
    return beat;
}

MusicBar MusicTrack::GetBar(TapeBeat beat) const
{
    MusicBar bar;
    bar.m_start = 0;
    u32 i = 0;
    u32 bars = 0;
    for (; i + 1 < m_signatures.size() && m_signatures[i + 1].m_beat.GetValue() <= beat.GetValue(); ++i)
        bars += (m_signatures[i + 1].m_beat.GetValue() - m_signatures[i].m_beat.GetValue()) / m_signatures[i].m_beatsPerBar;
    bar.m_length = m_signatures[i].m_beatsPerBar;
    s32 first = m_signatures[i].m_beat.GetValue();
    bar.m_index = (beat.GetValue() - first) / bar.m_length;
    bar.m_start = first + s32(bar.m_index) * bar.m_length;
    if (beat.GetValue() < bar.m_start)
    {
        --bar.m_index;
        bar.m_start = first + s32(bar.m_index) * bar.m_length;
    }
    bar.m_index += bars;
    // Beats per minute
    bar.m_speed = 60.0f * 48000.0f / f32((GetSample(TapeBeat(bar.m_start + bar.m_length)) - GetSample(TapeBeat(bar.m_start))) / bar.m_length);
    return bar;
}

inline s32 MusicTrack::GetSampleAt(f32 beat) const
{
    s32 whole = f32(floor(beat));
    s32 start = GetSample(TapeBeat(whole));
    s32 end = GetSample(TapeBeat(whole + 1));
    return start + u32(f32(end - start) * (beat - f32(floor(beat))));
}

s32 MusicTrack::GetSample(Beat beat) const
{
    s32 whole = f32(floor(beat.GetValue()));
    s32 start = GetSample(TapeBeat(whole));
    s32 end = GetSample(TapeBeat(whole + 1));
    f32 below = f32(floor(beat.GetValue()));
    f32 length = end - start;
    f32 part = beat.GetValue() - below;
    return start + u32(length * part);
}

f32 MusicTrack::GetTime(Beat beat) const { return f32(GetSampleAt(beat.GetValue())) / 48000.0f; }

Beat MusicTrack::GetBeatAt(f32 time) const { return Beat(GetBeat(s32(48000.0f * time))); }

f32 MusicTrack::GetVideoTime(Beat beat) const { return f32(GetSampleAt(beat.GetValue())) / 48000.0f - m_videoStart; }

TapeBeat MusicTrack::GetLength() const
{
    if (m_endBeat.GetValue() == 0)
        return TapeBeat(m_beats.size() - 1);
    return TapeBeat(m_endBeat.GetValue() - m_startBeat.GetValue());
}

TapeBeat MusicTrack::GetStartBeat() const { return m_startBeat; }

TapeBeat MusicTrack::GetEndBeat() const { return m_endBeat; }

TapeBeat MusicTrack::GetStart() const { return m_hasFadeInStart ? m_fadeInStart : m_startBeat; }

TapeBeat MusicTrack::GetEnd() const { return m_hasFadeOutEnd ? m_fadeOutEnd : m_endBeat; }

s32 MusicTrack::GetSample(TapeBeat beat) const
{
    if (beat.GetValue() < 0)
    {
        u32 length = GetBeatLength(0, 4);
        return length * beat.GetValue();
    }
    if (beat.GetValue() >= s32(m_beats.size()))
    {
        u32 length = GetBeatLength(m_beats.size() - 5, m_beats.size() - 1);
        return m_beats[m_beats.size() - 1] + length * (beat.GetValue() - m_beats.size() + 1);
    }
    return m_beats[beat.GetValue()];
}

u32 MusicTrack::GetBeatLength(u32 first, u32 last) const { return (m_beats[last] - m_beats[first]) / (last - first); }

void MusicTrack::SerializeUnk50(Serializer& serializer)
{
    if (serializer.m_reading)
    {
        Vector<s32> values;
        SerializeNumbers(serializer, values);
        m_unk50.clear();
        for (u32 i = 0; i < values.size(); ++i)
            m_unk50.push_back(TapeBeat(values[i]));
    }
    else
    {
        Vector<s32> values;
        for (u32 i = 0; i < m_unk50.size(); ++i)
            values.push_back(m_unk50[i].GetValue());
        SerializeNumbers(serializer, values);
    }
}

}  // namespace engine

#include "Metronome.h"
#include "Engine.h"

namespace engine {

const f32 Metronome::c_animationOffset = 0.5f;

Metronome::Metronome()
    : m_position(0.0f), m_time(0.0f), m_barInGroup(0), m_bar(0), m_barsPerGroup(0), m_beatsPerBar(0), m_beatUnit(0),
      m_beatsPerMinute(0), m_unk24(0.0f), m_beatLength(0.0f), m_beatPart(0.0f), m_isRunning(0), m_barLength(0.0f)
{
    g_engine.m_events->AddListener(EventMetronomeSetBPM::c_id, this);
}

Metronome::~Metronome() { g_engine.m_events->RemoveListener(EventMetronomeSetBPM::c_id, this); }

void Metronome::ReceiveEvent(GameEvent* event)
{
    if (EventMetronomeSetBPM* set = DynamicCast<EventMetronomeSetBPM>(event, EventMetronomeSetBPM::c_id))
        SetTempo(set->GetBeatsPerMinute(), 4, 4);
}

void Metronome::Reset()
{
    m_beatsPerMinute = 0;
    m_barsPerGroup = 0;
    m_beatsPerBar = 0;
    m_beatUnit = 0;
    m_beatLength = 0.0f;
    m_unk24 = 0.0f;
    m_beatPart = 0.0f;
    m_barLength = 0.0f;
    m_barInGroup = 0;
    m_bar = 0;
    m_time = 0.0f;
    m_isRunning = 0;
    m_position = 0.0f;
    m_unk38.clear();
    m_unk44.clear();
}

void Metronome::SetTempo(u32 beatsPerMinute, u32 beatsPerBar, u32 beatUnit)
{
    m_beatsPerMinute = beatsPerMinute;
    m_beatsPerBar = beatsPerBar;
    m_beatUnit = beatUnit;
    m_barsPerGroup = 4;
    m_beatLength = 60.0f / f32(beatsPerMinute) * (4.0f / f32(beatUnit));
    m_barLength = m_beatLength * f32(beatsPerBar);
    m_beatPart = 1.0f / f32(beatsPerBar);
}

void Metronome::Update(f32 time)
{
    if (!m_isRunning)
        return;
    m_time += time;
    if (m_time > m_barLength)
    {
        f32 bars = m_time / m_barLength;
        ++m_bar;
        m_barInGroup = m_barInGroup + 1 >= m_barsPerGroup ? 0 : m_barInGroup + 1;
        m_time -= m_barLength * f32(u32(bars));
    }
    m_position = m_time / m_barLength;
}

// The rest of a division, from 0 to y
static inline f32 GetRest(f32 x, f32 y)
{
    s32 count = s32(x / y);
    count = x >= 0.0f ? count : count - 1;
    f32 rest = x - y * f32(count);
    bbool isOutside = rest <= 0.0f || rest >= y;
    if (isOutside)
        return 0.0f;
    return rest;
}

f32 Metronome::GetPosition(bbool isOffsetInBeats, f32 offset, f32 speed) const
{
    if (m_barLength > 0.0f && m_beatsPerBar)
    {
        f32 bars = m_position + f32(m_bar);
        if (isOffsetInBeats)
            return GetRest(bars * speed + offset / f32(m_beatsPerBar), 1.0f);
        return GetRest(bars * speed + offset, 1.0f);
    }
    return 0.0f;
}

}  // namespace engine

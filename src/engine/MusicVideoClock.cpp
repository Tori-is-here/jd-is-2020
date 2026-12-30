#include "MusicVideoClock.h"

#include "MusicTrackData.h"

namespace engine {

MusicVideoClock::MusicVideoClock(SceneDataManager* data, SceneId scene, bbool isRelative, Beat start)
    : m_time(0.0), m_data(data), m_scene(scene), m_isRelative(isRelative), m_start(start)
{
}

f64 MusicVideoClock::GetTime() const { return m_time; }

void MusicVideoClock::Reset(Beat beat) { Update(beat); }

void MusicVideoClock::Update(Beat beat)
{
    if (m_data)
    {
        const MusicTrackData* data = m_data->Get<MusicTrackData>(m_scene);
        if (data)
        {
            if (m_isRelative)
                m_time = data->GetTrack().GetTime(beat + m_start) - data->GetTrack().GetTime(m_start);
            else
                m_time = data->GetTrack().GetVideoTime(beat);
        }
    }
    else
        m_time = beat.GetValue();
}

}  // namespace engine

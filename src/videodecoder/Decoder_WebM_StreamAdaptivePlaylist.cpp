#include "Decoder_WebM_StreamAdaptivePlaylist.h"
#include "Log.h"

#include <algorithm>

namespace videodecoder {

typedef Decoder_WebM_StreamAdaptivePlaylist::Entry Entry;

static bool IsNotLoaded(const Entry& entry)
{
    return !entry.m_loaded;
}











static void RetirePlaylistEntry(Entry& _plEntry)
{
    DECODER_ASSERT(_plEntry.m_representation, "_plEntry->m_representation is expected to exist!");
    _plEntry.m_representation->RetirePrefetchRequest(_plEntry.m_start, _plEntry.m_end);
}

static long long GetFrameTime(const Entry& entry, int frame)
{
    const mkvparser::VideoTrack* track = static_cast<const mkvparser::VideoTrack*>(entry.m_representation->GetSegment()->GetTracks()->GetTrackByType(mkvparser::Track::kVideo));
    double framesPerSecond = track && track->GetFrameRate() > 0.0 ? track->GetFrameRate() : 25.0;
    double frameTime = 1000000000.0 / framesPerSecond;
    return frame * frameTime;
}

struct EndsAfter {
    EndsAfter(long long time) : m_time(time) {}
    bool operator()(const Entry& entry) const { return m_time < entry.m_end; }

    long long m_time;
};

struct ContainsFrame {
    ContainsFrame(int frame, bool nextIfLater) : m_frame(frame), m_nextIfLater(nextIfLater) {}
    bool operator()(const Entry& entry) const
    {
        long long time = GetFrameTime(entry, m_frame);
        if (time < entry.m_end)
            return entry.m_representation->FindCuePointForTime(entry.m_start, entry.m_end, time, m_nextIfLater, false) != NULL;
        return false;
    }

    int m_frame;
    bool m_nextIfLater;
};

void Decoder_WebM_StreamAdaptivePlaylist::RetireEntries(long long time)
{
    Entries::iterator end = std::find_if(m_entries.begin(), m_entries.end(), EndsAfter(time));
    std::for_each(m_entries.begin(), end, RetirePlaylistEntry);
    m_entries.erase(m_entries.begin(), end);
}

void Decoder_WebM_StreamAdaptivePlaylist::Update(long long)
{
    if (!m_entries.empty())
    {
        Entry& entry = m_entries.back();
        if (!entry.m_loaded)
            entry.m_loaded = entry.m_representation->IsPrefetchRequestFinished(entry.m_start, entry.m_end);
    }
}

bool Decoder_WebM_StreamAdaptivePlaylist::NeedsNewEntry(long long time) const
{
    if (!m_entries.empty())
        return (m_entries.back().m_loaded && m_entries.back().m_end != m_duration ? true : false) && m_entries.back().m_end < time + 15000000000LL;
    return true;
}















bool Decoder_WebM_StreamAdaptivePlaylist::AppendNewPlaylistElement(Decoder_WebM_StreamAdaptiveFile* representation)
{
    DECODER_ASSERT(representation, "Representation is expected to exist!");
    Entry entry;
    entry.m_representation = representation;
    entry.m_start = GetEnd();
    entry.m_end = entry.m_start + 5000000000LL;
    entry.m_loaded = false;
    if (entry.m_representation->Prefetch(entry.m_start, entry.m_end))
    {
        m_entries.push_back(entry);
        return true;
    }
    return false;
}





bool Decoder_WebM_StreamAdaptivePlaylist::NeedsRepresentationSwitch(long long time, long long nextTime, Decoder_WebM_StreamAdaptiveFile* active) const
{
    if (!m_entries.empty())
    {
        Entries::const_iterator current = std::find_if(m_entries.begin(), m_entries.end(), EndsAfter(time));
        DECODER_ASSERT(current != m_entries.end(), "current playlist entry is expected to exist!");
        if (!(nextTime < current->m_end))
        {
            Entries::const_iterator next = std::find_if(m_entries.begin(), m_entries.end(), EndsAfter(nextTime));
            return next != m_entries.end() && next->m_representation != current->m_representation;
        }
        return current->m_representation != active;
    }
    return false;
}

const Entry* Decoder_WebM_StreamAdaptivePlaylist::FindEntry(long long time) const
{
    Entries::const_iterator i = std::find_if(m_entries.begin(), m_entries.end(), EndsAfter(time));
    return i != m_entries.end() ? &*i : NULL;
}

long long Decoder_WebM_StreamAdaptivePlaylist::GetLoadedEnd() const
{
    for (Entries::const_reverse_iterator i = m_entries.rbegin(), end = m_entries.rend(); i != end; ++i)
        if (i->m_loaded)
            return i->m_end;
    if (!m_entries.empty())
    {
        const Entry& entry = m_entries[0];
        return entry.m_start;
    }
    return 0;
}

unsigned int Decoder_WebM_StreamAdaptivePlaylist::GetBitRate() const
{
    unsigned int unk40 = 0;
    unsigned int unk44 = 0;
    for (Entries::const_reverse_iterator i = m_entries.rbegin(), end = m_entries.rend(); i != end; ++i)
    {
        unk40 = i->m_representation->GetStreamUnk40();
        if (unk40)
            break;
        if (!unk44)
            unk44 = i->m_representation->GetStreamUnk44();
    }
    if (unk40)
        unk44 = unk40;
    return unk44;
}

bool Decoder_WebM_StreamAdaptivePlaylist::FindSeekTarget(int frame, bool nextIfLater, SeekTarget* target) const
{
    bool result = false;
    target->m_representation = NULL;
    target->m_cue = NULL;
    Entries::const_iterator loadedEnd = std::find_if(m_entries.begin(), m_entries.end(), IsNotLoaded);
    Entries::const_iterator i = std::find_if(m_entries.begin(), loadedEnd, ContainsFrame(frame, nextIfLater));
    if (i != loadedEnd)
    {
        const Entry& entry = *i;
        long long time = GetFrameTime(entry, frame);
        target->m_representation = entry.m_representation;
        target->m_cue = target->m_representation->FindCuePointForTime(entry.m_start, entry.m_end, time, nextIfLater, true);
        result = true;
    }
    else if (loadedEnd != m_entries.begin())
    {
        i = loadedEnd - 1;
        const Entry& entry = *i;
        target->m_representation = entry.m_representation;
        target->m_cue = target->m_representation->FindCuePointForTime(entry.m_start, entry.m_end, entry.m_end, false, true);
    }
    return result;
}

}  // namespace videodecoder

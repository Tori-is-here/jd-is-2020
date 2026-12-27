#ifndef VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEPLAYLIST_H
#define VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEPLAYLIST_H

#include "Decoder_WebM_StreamAdaptiveFile.h"

#include <deque>

namespace videodecoder {

// Which version of the video to show from when to when
class Decoder_WebM_StreamAdaptivePlaylist {
public:
    struct Entry {
        long long m_start;
        long long m_end;
        Decoder_WebM_StreamAdaptiveFile* m_representation;
        bool m_loaded;
    };

    struct SeekTarget {
        SeekTarget() : m_representation(NULL), m_cue(NULL) {}

        Decoder_WebM_StreamAdaptiveFile* m_representation;
        const mkvparser::CuePoint* m_cue;
    };

    Decoder_WebM_StreamAdaptivePlaylist() : m_duration(0) {}

    bool Init(long long duration)
    {
        m_duration = duration;
        return true;
    }
    void Shutdown() { m_entries.clear(); }

    // Removes what is before a time
    void RetireEntries(long long time);
    void Update(long long time);
    bool NeedsNewEntry(long long time) const;
    bool AppendNewPlaylistElement(Decoder_WebM_StreamAdaptiveFile* representation);
    bool NeedsRepresentationSwitch(long long time, long long nextTime, Decoder_WebM_StreamAdaptiveFile* active) const;
    const Entry* FindEntry(long long time) const;
    // Until when the video has been loaded
    long long GetLoadedEnd() const;
    unsigned int GetBitRate() const;
    bool FindSeekTarget(int frame, bool nextIfLater, SeekTarget* target) const;

    long long GetEnd() const
    {
        return !m_entries.empty() ? m_entries.back().m_end : 0;
    }
    Decoder_WebM_StreamAdaptiveFile* GetLastRepresentation() const
    {
        return !m_entries.empty() ? m_entries.back().m_representation : NULL;
    }

private:
    typedef std::deque<Entry, Allocator<Entry, MemoryTag_Cache> > Entries;

    Entries m_entries;
    long long m_duration;
};

}  // namespace videodecoder

#endif

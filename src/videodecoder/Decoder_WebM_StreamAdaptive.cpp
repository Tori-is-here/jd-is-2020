#include "Decoder_WebM_StreamAdaptive.h"
#include "ForEach.h"
#include "Log.h"
#include "Memory.h"

#include <algorithm>
#include <functional>

namespace videodecoder {

typedef Decoder_WebM_StreamAdaptiveFile File;

Decoder_WebM_StreamAdaptive::Decoder_WebM_StreamAdaptive()
    : m_active(NULL), m_stream(NULL), m_frameTime(40000000), m_starving(false)
{
    m_config.SetDefaults();
}

bool Decoder_WebM_StreamAdaptive::Init(InStream* stream, const DecoderConfig* config)
{
    m_stream = static_cast<InStream_MPD*>(stream);
    m_config = *config;
    bool result = m_stream && CreateFiles();
    result = result && InitAndActivateFirstRepresentation();
    result = result && m_playlist.Init(m_active ? m_active->GetDuration() : 0);
    result = result && InitOtherRepresentations();
    return result;
}

void Decoder_WebM_StreamAdaptive::Shutdown()
{
    m_initializer.Shutdown();
    m_playlist.Shutdown();
    DestroyFiles();
    m_stream = NULL;
}

void Decoder_WebM_StreamAdaptive::Update()
{
    long long time = GetTime();
    UpdatePlaylist(time);
    UpdateFiles(time);
    if (m_starving)
        m_starving = IsStillStarving(time);
}






















bool Decoder_WebM_StreamAdaptive::AdvanceToNextBlock()
{
    bool result = false;
    if (!m_starving)
    {
        long long time = GetTime();
        long long nextTime = time + m_frameTime;
        if (m_playlist.NeedsRepresentationSwitch(time, nextTime, m_active))
        {
            result = SwitchRepresentation(nextTime, false);
        }
        else
        {
            DECODER_ASSERT(m_active, "active representation is expected to exist!");
            result = m_active->AdvanceToNextBlock();
        }
        m_starving = !result;
    }
    return result;
}

static int GetFrame(const mkvparser::CuePoint* cue, const mkvparser::Segment* segment)
{
    const mkvparser::VideoTrack* track = static_cast<const mkvparser::VideoTrack*>(segment->GetTracks()->GetTrackByType(mkvparser::Track::kVideo));
    double framesPerSecond = track && track->GetFrameRate() > 0.0 ? track->GetFrameRate() : 25.0;
    double time = cue->GetTime(segment) / 1000000000.0;
    return time * framesPerSecond;
}










Decoder_WebM_Stream::SeekResult Decoder_WebM_StreamAdaptive::DoSeek(int frame, bool unk, int, int* found)
{
    SeekResult result = SeekResult_EndOfStream;
    Decoder_WebM_StreamAdaptivePlaylist::SeekTarget target;
    bool isLoaded = m_playlist.FindSeekTarget(frame, unk, &target);
    if (!isLoaded)
        DECODER_LOG(LogLevel_Low, "Couldn't find representation for the seek frame %d on %s", frame, m_stream->GetName());
    if (target.m_representation)
    {
        if (target.m_cue)
        {
            long long time = target.m_cue->GetTime(target.m_representation->GetSegment());

            if (target.m_representation == m_active && time == m_active->GetTime())
            {
                DECODER_WARN(LogLevel_Low, "repeating a seek to the same position; probably starving");
            }
            else
            {
                bool switched = SwitchRepresentation(time, true);


                if (!switched)
                    DECODER_LOG(LogLevel_Low, "Failed to switch to selected representation during seeking on %s", frame, m_stream->GetName());
                if (switched)
                {
                    *found = GetFrame(target.m_cue, target.m_representation->GetSegment());
                    result = SeekResult_Ok;
                }
            }
        }
        else
        {


            DECODER_WARN(LogLevel_Low, "Couldn't find cue when seeking a frame ahead %d on %s", frame, m_stream->GetName());
            result = SeekResult_Failed;
        }
    }
    if (!m_starving)
        m_starving = !isLoaded;
    return result;
}

const char* Decoder_WebM_StreamAdaptive::GetName()
{
    return m_stream ? m_stream->GetName() : NULL;
}












bool Decoder_WebM_StreamAdaptive::CreateFiles()
{
    bool result = false;
    for (InStream_MPD::List::iterator i = m_stream->GetRepresentations().begin(), end = m_stream->GetRepresentations().end(); i != end; ++i)
    {
        const RepresentationRuntimeData& representation = *i;
        m_files.push_back(new (Alloc(sizeof(File), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) File(representation));
        result = true;
    }
    return result;
}





static void DestroyFile(File* file)
{
    file->Shutdown();
    Delete(file, __FILE__, __LINE__);
}

static long long GetFrameTime(File* file)
{
    double framesPerSecond = static_cast<const mkvparser::VideoTrack*>(file->GetSegment()->GetTracks()->GetTrackByType(mkvparser::Track::kVideo))->GetFrameRate();
    if (framesPerSecond > 0.0)
        return 1000000000.0 / framesPerSecond;
    return 40000000;
}





static void UpdateRepresentation(File* file, long long time)
{
    DECODER_ASSERT(file, "file is expected to exist!");
    if (file->IsInitialized())
        file->Update(time);
}

static bool IsInitialized(File* file)
{
    return file->IsInitialized();
}

void Decoder_WebM_StreamAdaptive::DestroyFiles()
{
    ForEach(m_files, DestroyFile);
    m_files.clear();
}

















bool Decoder_WebM_StreamAdaptive::InitAndActivateFirstRepresentation()
{
    DECODER_ASSERT(!m_files.empty(), "At least one representation must exist!");
    m_active = m_files[0];
    bool result = m_active->Init(m_config);
    result = result && m_active->InitState();
    if (result)
        m_frameTime = GetFrameTime(m_active);
    return result;
}

bool Decoder_WebM_StreamAdaptive::InitOtherRepresentations()
{
    if (m_files.size() > 1)
    {
        bool result = m_initializer.Init(m_config.m_threading.m_loadProcessor);
        Files::iterator second = m_files.begin();
        ++second;
        return result && m_initializer.Start(second, m_files.end(), m_config);
    }
    return true;
}







bool Decoder_WebM_StreamAdaptive::SwitchRepresentation(long long time, bool isSeeking)
{
    bool result = false;
    const Decoder_WebM_StreamAdaptivePlaylist::Entry* entry = m_playlist.FindEntry(time);
    if (entry)
    {
        result = entry->m_representation->Activate(entry->m_start, entry->m_end, isSeeking ? time : entry->m_start);
        if (result)
        {
            if (isSeeking)
            {
                DECODER_INFO(LogLevel_Low, "Adaptive: Seek activated representation %u (old %u) at time %llu", entry->m_representation->GetId(), m_active->GetId(), time);
            }
            else
            {
                DECODER_INFO(LogLevel_Low, "Adaptive: Activated representation %u (old %u) at time %llu", entry->m_representation->GetId(), m_active->GetId(), time);
            }
            m_active = entry->m_representation;
        }
    }
    return result;
}

void Decoder_WebM_StreamAdaptive::UpdatePlaylist(long long time)
{
    m_playlist.RetireEntries(time);
    m_playlist.Update(time);
    if (m_playlist.NeedsNewEntry(time))
    {
        File* file = ChooseRepresentation(time, m_playlist.GetEnd());
        m_playlist.AppendNewPlaylistElement(file);
    }
}

// Tries the versions around the last one, until loading more of one of them keeps
// between 5 and 15 seconds of the video loaded
File* Decoder_WebM_StreamAdaptive::ChooseRepresentation(long long time, long long end) const
{
    enum { Direction_None, Direction_Higher, Direction_Lower };

    File* last = m_playlist.GetLastRepresentation();
    File* file = last ? last : m_active;
    File* best = file;
    long long buffered = end - time;
    double maxLoadTime = 120.0;
    unsigned int bitRate = m_playlist.GetBitRate();
    if (!bitRate)
        bitRate = file->GetStreamUnk44();
    BufferEstimate estimate;
    bool result = true;
    int direction = Direction_None;
    while (file && result && bitRate)
    {
        result = file->EstimateBuffer(maxLoadTime, end, bitRate, buffered, &estimate);
        if (result)
        {
            if (estimate.m_time < 5000000000LL)
            {
                if (direction != Direction_Higher)
                {
                    best = file;
                    file = FindLowerRepresentation(file);
                    direction = Direction_Lower;
                }
                else
                {
                    file = NULL;
                }
            }
            else if (estimate.m_time > 15000000000LL)
            {
                best = file;
                if (direction != Direction_Lower)
                {
                    file = FindHigherRepresentation(file);
                    direction = Direction_Higher;
                }
                else
                {
                    file = NULL;
                }
            }
            else
            {
                best = file;
                file = NULL;
            }
        }
    }
    return best;
}

template <class I>
static File* FindNextInitialized(I first, I last, File* file)
{
    I i = std::find(first, last, file);
    if (i != last)
    {
        ++i;
        I next = std::find_if(i, last, IsInitialized);
        if (next != last)
            return *next;
    }
    return NULL;
}

File* Decoder_WebM_StreamAdaptive::FindHigherRepresentation(File* file) const
{
    return FindNextInitialized(m_files.begin(), m_files.end(), file);
}

File* Decoder_WebM_StreamAdaptive::FindLowerRepresentation(File* file) const
{
    return FindNextInitialized(m_files.rbegin(), m_files.rend(), file);
}

void Decoder_WebM_StreamAdaptive::UpdateFiles(long long time)
{
    ForEach(m_files, std::bind2nd(std::ptr_fun(UpdateRepresentation), time));
}

bool Decoder_WebM_StreamAdaptive::IsStillStarving(long long time) const
{
    long long duration = GetSegment()->GetDuration();
    long long end = std::min(time + 10000000000LL, duration);
    return m_playlist.GetLoadedEnd() < end;
}

}  // namespace videodecoder

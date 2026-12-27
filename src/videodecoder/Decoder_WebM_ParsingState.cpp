#include "Decoder_WebM_ParsingState.h"
#include "Log.h"

namespace videodecoder {

ParsingState::ParsingState()
{
    Clear();
}






bool ParsingState::Init(mkvparser::IMkvReader* reader)
{
    if (!m_segment)
    {
        mkvparser::EBMLHeader header;
        long long position = 0;
        long long status = header.Parse(reader, position);
        if (status != 0)
        {
            DECODER_LOG(LogLevel_High, "WebM parse error: Failed to parse webm header.");
            if (status == mkvparser::E_FILE_FORMAT_INVALID)
                DECODER_LOG(LogLevel_High, "WebM parse error: Not a webm file / Not a valid file.");
            return false;
        }


        status = mkvparser::Segment::CreateInstance(reader, position, m_segment);
        if (status != 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Failed reading the first webm segment.");
            return false;
        }


        status = m_segment->ParseHeaders();
        if (status > 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Failed parsing the segment headers. Only partially read.");
            return false;
        }
        if (status < 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Failed parsing the segment headers.");
            return false;
        }

        if (!LoadCues())
            return false;





        m_segment->SetMaxClusterCount(5);
        m_segment->AddCacheClient(this);
    }
    else
    {
        DECODER_LOG(LogLevel_Low, "ParsingState::Init() called on already initialized object. Call Shutdown() before!");
        return false;
    }
    return true;
}

void ParsingState::Shutdown()
{
    if (m_segment)
    {
        m_segment->RemoveCacheClient(this);
        delete m_segment;
        Clear();
    }
}

bool ParsingState::CanRemove(const mkvparser::Cluster* cluster)
{
    if (m_block)
        return m_block->GetCluster() != cluster;
    return true;
}
// The cues tell where in the file the video can be started
bool ParsingState::LoadCues()
{
    DECODER_ASSERT(m_segment, "Calling LoadCues() on a non-initialized parser state!");



    mkvparser::Cues* cues = m_segment->GetCues();
    if (!cues)
    {
        const mkvparser::SeekHead* seekHead = m_segment->GetSeekHead();
        if (!seekHead)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: No seek head element.");
            return false;
        }



        int count = seekHead->GetCount();
        for (int i = 0; i < count; ++i)
        {
            const mkvparser::SeekHead::Entry* entry = seekHead->GetEntry(i);
            if (entry->id == 0x0C53BB6B)
            {
                long long position = entry->pos;
                long status = m_segment->ParseCues(position);
                if (status < 0)
                {
                    DECODER_LOG(LogLevel_Low, "WebM parse error: Failed to parse cues");
                    return false;
                }

                if (status > 0)
                {
                    DECODER_LOG(LogLevel_Low, "WebM parse error: Cues entry data not all loaded - shouldn't happen unless we're streaming");
                    return false;
                }

                cues = m_segment->GetCues();
                if (!cues)
                {
                    DECODER_LOG(LogLevel_High, "WebM parse error: Failed to parse cues");
                    return false;
                }
                break;
            }
        }
    }
    if (!cues)
    {
        DECODER_WARN(LogLevel_Medium, "In ParsingState::LoadCues(), cues not found!");
        return false;
    }

    while (!cues->DoneParsing())
        cues->LoadCuePoint();
    return true;
}

void ParsingState::Clear()
{
    m_segment = NULL;
    m_block = NULL;
    m_endOfFile = false;
}

}  // namespace videodecoder

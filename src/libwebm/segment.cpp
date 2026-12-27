// Copyright (c) 2012 The WebM project authors. All Rights Reserved.
//
// Use of this source code is governed by a BSD-style license
// that can be found in the LICENSE file in the root of the source
// tree. An additional intellectual property rights grant can be found
// in the file PATENTS.  All contributing project authors may
// be found in the AUTHORS file in the root of the source tree.
//
// Altered from the original: the game keeps its own edited copy of this library,
// split into one file per class. The way it is split here, and the names of the
// files and functions that the public version does not have, are guesses.

#include "mkvparser.hpp"

using namespace mkvparser;


Segment::Segment(IMkvReader* pReader, const ElementHeader& header) :
    m_pReader(pReader),
    m_header(header),
    m_pos(-1),
    m_pSeekHead(NULL),
    m_pInfo(NULL),
    m_pTracks(NULL),
    m_pCues(NULL)
{
    m_clusters.m_clusters.reserve(2048);
}


Segment::~Segment()
{
    m_clusters.Clear();

    delete m_pTracks;
    delete m_pInfo;
    delete m_pCues;
    delete m_pSeekHead;
}


long long Segment::CreateInstance(
    IMkvReader* pReader,
    long long pos,
    Segment*& pSegment)
{
    assert(pReader);
    assert(pos >= 0);

    pSegment = NULL;

    long long total, available;

    const long status = pReader->Length(&total, &available);

    if (status < 0) //error
        return status;

    if (available < 0)
        return -1;

    if ((total >= 0) && (available > total))
        return -1;

    for (;;)
    {
        ElementHeader element;
        const long long result = element.Parse(pReader, pos);

        if (result != 0)
            return result;

        if (element.m_id == 0x08538067)  //Segment ID
        {
            pSegment = new Segment(pReader, element);

            if (pSegment == NULL)
                return -1;  //generic error

            return 0;  //success
        }

        if ((total >= 0) && ((element.m_payload + element.m_size) > total))
            return E_FILE_FORMAT_INVALID;

        if ((element.m_payload + element.m_size) > available)
            return E_BUFFER_NOT_FULL;

        pos += element.GetTotalSize();
    }
}


long long Segment::ParseHeaders()
{
    //Outermost (level 0) segment object has been constructed,
    //and pos designates start of payload.  We need to find the
    //inner (level 1) elements.
    long long total, available;

    const long status = m_pReader->Length(&total, &available);

    if (status < 0) //error
        return status;

    long long pos = m_header.m_payload;
    const long long segment_stop = m_header.GetEnd();

    for (;;)
    {
        if ((total >= 0) && (pos >= total))
            break;

        if ((segment_stop >= 0) && (pos >= segment_stop))
            break;

        ElementHeader element;
        const long long result = element.Parse(m_pReader, pos);

        if (result)
            return result;

        if (element.m_id == 0x0F43B675)  //Cluster ID
        {
            m_pos = pos;
            break;
        }

        if ((segment_stop >= 0) && (element.GetEnd() > segment_stop))
            return E_FILE_FORMAT_INVALID;

        //We read EBML elements either in total or nothing at all.

        if (element.GetEnd() > available)
            return E_BUFFER_NOT_FULL;

        if (element.m_id == 0x0549A966)  //Segment Info ID
        {
            if (m_pInfo)
                return E_FILE_FORMAT_INVALID;

            m_pInfo = new SegmentInfo(this, element);

            if (m_pInfo == NULL)
                return -1;

            const long status = m_pInfo->Parse();

            if (status)
                return status;
        }
        else if (element.m_id == 0x0654AE6B)  //Tracks ID
        {
            if (m_pTracks)
                return E_FILE_FORMAT_INVALID;

            m_pTracks = new Tracks(this, element);

            if (m_pTracks == NULL)
                return -1;

            const long status = m_pTracks->Parse();

            if (status)
                return status;
        }
        else if (element.m_id == 0x0C53BB6B)  //Cues ID
        {
            if (m_pCues == NULL)
            {
                m_pCues = new Cues(this, element);

                if (m_pCues == NULL)
                    return -1;
            }
        }
        else if (element.m_id == 0x014D9B74)  //SeekHead ID
        {
            if (m_pSeekHead == NULL)
            {
                m_pSeekHead = new SeekHead(this, element);

                if (m_pSeekHead == NULL)
                    return -1;

                const long status = m_pSeekHead->Parse();

                if (status)
                    return status;
            }
        }

        pos += element.GetTotalSize();
    }

    if (m_pInfo == NULL)  //TODO: liberalize this behavior
        return E_FILE_FORMAT_INVALID;

    if (m_pTracks == NULL)
        return E_FILE_FORMAT_INVALID;

    return 0;  //success
}


long Segment::ParseCues(long long offset)
{
    if (m_pCues)
        return 0;  //success

    if (offset < 0)
        return -1;

    long long total, avail;

    const int status = m_pReader->Length(&total, &avail);

    if (status < 0)  //error
        return status;

    const long long pos = offset + m_header.m_payload;

    if ((total < 0) || (pos >= total))
        return 1;  //don't bother parsing

    const long long segment_stop = m_header.GetEnd();

    ElementHeader element;
    const long long result = element.Parse(m_pReader, pos);

    if (result)
        return static_cast<long>(result);

    if (element.m_id != 0x0C53BB6B)  //Cues ID
        return E_FILE_FORMAT_INVALID;

    const long long element_stop = element.GetEnd();

    if ((segment_stop >= 0) && (element_stop > segment_stop))
        return E_FILE_FORMAT_INVALID;

    if ((total >= 0) && (element_stop > total))
        return 1;  //don't bother parsing anymore

    if (element_stop > avail)
        return E_BUFFER_NOT_FULL;

    m_pCues = new Cues(this, element);

    return 0;  //success
}


long Segment::ParseFirst(const Cluster*& pFirst)
{
    const Cluster* const pCluster = GetFirst();

    if (pCluster && (pCluster->GetElementStart() == m_pos))
    {
        pFirst = pCluster;
        return 0;
    }

    return ParseCluster(m_pos, pFirst);
}


long Segment::ParseNext(const Cluster* const& pCurr, const Cluster*& pNext)
{
    const long long pos = pCurr->GetElementStart() + pCurr->GetElementSize();
    const Cluster* const pCluster = GetNext(pCurr);

    if (pCluster && (pCluster->GetElementStart() == pos))
    {
        pNext = pCluster;
        return 0;
    }

    return ParseCluster(pos, pNext);
}


long long Segment::GetDuration() const
{
    return m_pInfo->GetDuration();
}


const Cluster* Segment::GetFirst() const
{
    if (m_clusters.m_clusters.empty())
        return NULL;

    return m_clusters.m_clusters[0];
}


// Orders clusters by position
struct ClusterLess
{
    bool operator()(const Cluster* a, const Cluster* b) const
    {
        return a->GetPosition() < b->GetPosition();
    }
};


const Cluster* Segment::GetNext(const Cluster* pCurr) const
{
    ClusterCache::clusters_t::const_iterator i = std::lower_bound(
        m_clusters.m_clusters.begin(), m_clusters.m_clusters.end(),
        pCurr, ClusterLess());

    ++i;

    if (i != m_clusters.m_clusters.end())
        return *i;

    return NULL;
}


// Compares clusters with a position, for the searches below
struct ClusterPosCompare
{
    ClusterPosCompare(long long pos) : m_pos(pos) {}

    bool operator()(const Cluster* a, const Cluster* b) const
    {
        if (a)
            return a->GetPosition() < m_pos;

        if (b)
            return b->GetPosition() < m_pos;

        return false;
    }

    long long m_pos;
};


const BlockEntry* Segment::GetBlock(
    const CuePoint& cp,
    const CuePoint::TrackPosition& tp)
{
    const long long pos = tp.m_pos;
    const Cluster* pCluster;

    const ClusterCache::clusters_t::iterator i = std::lower_bound(
        m_clusters.m_clusters.begin(), m_clusters.m_clusters.end(),
        (Cluster*)NULL, ClusterPosCompare(pos));

    if (i != m_clusters.m_clusters.end() && *i && (*i)->GetPosition() == pos)
        pCluster = *i;
    else if (ParseCluster(pos + m_header.m_payload, pCluster))
        pCluster = NULL;

    if (pCluster)
        return pCluster->GetEntry(cp, tp);

    return NULL;
}


long Segment::ParseCluster(long long pos, const Cluster*& pResult)
{
    long long total, avail;

    const int status = m_pReader->Length(&total, &avail);

    if (status < 0)  //error
        return status;

    const long long segment_stop = m_header.GetEnd();

    for (;;)
    {
        if ((total >= 0) && (pos >= total))
            return 1;  //EOF

        if ((segment_stop >= 0) && (pos >= segment_stop))
            return 1;  //EOF

        ElementHeader element;
        const long long result = element.Parse(m_pReader, pos);

        if (result)
            return static_cast<long>(result);

        if (element.m_size == 0)  //weird
        {
            pos += element.GetTotalSize();
            continue;
        }

        if ((segment_stop >= 0) && (element.GetEnd() > segment_stop))
            return E_FILE_FORMAT_INVALID;

        if (element.GetEnd() > avail)
            return E_BUFFER_NOT_FULL;

        if (element.m_id == 0x0C53BB6B)  //Cues ID
        {
            if (m_pCues == NULL)
                m_pCues = new Cues(this, element);

            pos += element.GetTotalSize();
            continue;
        }

        if (element.m_id != 0x0F43B675)  //Cluster ID
        {
            pos += element.GetTotalSize();
            continue;
        }

        const long long off = element.m_start - m_header.m_payload;

        const ClusterCache::clusters_t::iterator i = std::lower_bound(
        m_clusters.m_clusters.begin(), m_clusters.m_clusters.end(),
        (Cluster*)NULL, ClusterPosCompare(off));

        if (i != m_clusters.m_clusters.end() && *i && (*i)->GetPosition() == off)
        {
            pos += element.GetTotalSize();
            pResult = *i;
            return 0;
        }

        Cluster* const pCluster = Cluster::Create(this, element);
        m_clusters.Insert(i, pCluster);

        pos += element.GetTotalSize();
        pResult = pCluster;
        return 0;
    }
}


long long Segment::GetPayload() const
{
    return m_header.m_payload;
}


const Tracks* Segment::GetTracks() const
{
    return m_pTracks;
}

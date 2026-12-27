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

#include <algorithm>

using namespace mkvparser;

Cues::Cues(Segment* pSegment, const ElementHeader& header) :
    m_pSegment(pSegment),
    m_header(header),
    m_pos(m_header.m_payload)
{
    m_cue_points.reserve(2048);
}


Cues::~Cues()
{
    cue_points_t::iterator i = m_cue_points.begin();
    const cue_points_t::iterator j = m_cue_points.end();

    for (; i != j; ++i)
        delete *i;
}


bool Cues::DoneParsing() const
{
    const long long stop = m_header.GetEnd();
    return (m_pos >= stop);
}


bool Cues::LoadCuePoint()
{
    const long long stop = m_header.GetEnd();

    if (m_pos >= stop)
        return false;  //nothing else to do

    IMkvReader* const pReader = m_pSegment->m_pReader;

    while (m_pos < stop)
    {
        ElementHeader element;
        element.Parse(pReader, m_pos);

        if (element.m_id != 0x3B)  //CuePoint ID
        {
            m_pos += element.GetTotalSize();
            continue;
        }

        const long idx = m_cue_points.size();
        CuePoint* const pCP = new CuePoint(idx, m_pos);

        pCP->Load(pReader);
        m_cue_points.push_back(pCP);

        m_pos += element.GetTotalSize();
        return true;  //yes, we loaded a cue point
    }

    return false;  //no, we did not load a cue point
}


// Orders cue points by time, for the search below
struct CueTimeCompare
{
    CueTimeCompare(long long time_ns, const Segment* pSegment) :
        m_time_ns(time_ns), m_pSegment(pSegment) {}

    bool operator()(const CuePoint* a, const CuePoint* b) const
    {
        if (a)
            return a->GetTime(m_pSegment) < m_time_ns;

        if (b)
            return b->GetTime(m_pSegment) < m_time_ns;

        return false;
    }

    long long m_time_ns;
    const Segment* m_pSegment;
};


bool Cues::Find(
    long long time_ns,
    const Track* pTrack,
    const CuePoint*& pCP,
    const CuePoint::TrackPosition*& pTP) const
{
    if (m_cue_points.empty())
        return false;

    cue_points_t::const_iterator i = std::lower_bound(
        m_cue_points.begin(), m_cue_points.end(), (CuePoint*)NULL,
        CueTimeCompare(time_ns, m_pSegment));

    if (i == m_cue_points.end())
    {
        --i;
    }
    else if ((*i)->GetTime(m_pSegment) > time_ns)
    {
        if (i != m_cue_points.begin())
            --i;
        else
            return false;
    }

    pCP = *i;
    pTP = pCP->Find(pTrack);

    return (pTP != NULL);
}


const CuePoint* Cues::GetNext(const CuePoint* pCurr) const
{
    if (pCurr == NULL)
        return NULL;

    const long index = pCurr->m_index + 1;

    if (index >= static_cast<long>(m_cue_points.size()))
        return NULL;

    return m_cue_points[index];
}


const BlockEntry* Cues::GetBlock(
    const CuePoint* pCP,
    const CuePoint::TrackPosition* pTP) const
{
    if (pCP == NULL)
        return NULL;

    if (pTP == NULL)
        return NULL;

    return m_pSegment->GetBlock(*pCP, *pTP);
}

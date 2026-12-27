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

CuePoint::CuePoint(long idx, long long pos) :
    m_element_start(0),
    m_element_size(0),
    m_index(idx),
    m_timecode(-1 * pos)
{
}


CuePoint::~CuePoint()
{
}


void CuePoint::Load(IMkvReader* pReader)
{
    if (m_timecode >= 0)  //already loaded
        return;

    long long pos_ = -m_timecode;
    const long long element_start = pos_;

    long len;

    ReadUInt(pReader, pos_, len);  //CuePoint ID
    pos_ += len;  //consume ID

    const long long size = ReadUInt(pReader, pos_, len);
    pos_ += len;  //consume Size field

    const long long stop = pos_ + size;
    const long long element_size = stop - element_start;

    long long pos = pos_;

    while (pos < stop)
    {
        long len;

        const long long id = ReadUInt(pReader, pos, len);
        pos += len;  //consume ID

        const long long size = ReadUInt(pReader, pos, len);
        pos += len;  //consume Size field

        if (id == 0x33)  //CueTime ID
            m_timecode = UnserializeUInt(pReader, pos, size);

        else if (id == 0x37) //CueTrackPosition(s) ID
        {
            TrackPosition tp;

            tp.Parse(pReader, pos, size);
            m_track_positions.push_back(tp);
        }

        pos += size;  //consume payload
    }

    m_element_start = element_start;
    m_element_size = element_size;
}


void CuePoint::TrackPosition::Parse(
    IMkvReader* pReader,
    long long start_,
    long long size_)
{
    const long long stop = start_ + size_;
    long long pos = start_;

    m_track = -1;
    m_pos = -1;
    m_block = 1;  //default

    while (pos < stop)
    {
        long len;

        const long long id = ReadUInt(pReader, pos, len);
        assert(id >= 0);  //TODO
        assert((pos + len) <= stop);

        pos += len;  //consume ID

        const long long size = ReadUInt(pReader, pos, len);
        assert(size >= 0);
        assert((pos + len) <= stop);

        pos += len;  //consume Size field
        assert((pos + size) <= stop);

        if (id == 0x77)  //CueTrack ID
            m_track = UnserializeUInt(pReader, pos, size);

        else if (id == 0x71)  //CueClusterPos ID
            m_pos = UnserializeUInt(pReader, pos, size);

        else if (id == 0x1378)  //CueBlockNumber
            m_block = UnserializeUInt(pReader, pos, size);

        pos += size;  //consume payload
        assert(pos <= stop);
    }

    assert(m_pos >= 0);
    assert(m_track > 0);
    //assert(m_block > 0);
}


const CuePoint::TrackPosition* CuePoint::Find(const Track* pTrack) const
{
    const long long n = pTrack->GetNumber();

    typedef std::vector<TrackPosition, Allocator<TrackPosition> > positions_t;

    positions_t::const_iterator i = m_track_positions.begin();
    const positions_t::const_iterator j = m_track_positions.end();

    for (; i != j; ++i)
    {
        const TrackPosition& p = *i;

        if (p.m_track == n)
            return &p;
    }

    return NULL;  //no matching track number found
}


// Weak until Decoder_WebM_StreamAdaptiveFile.cpp is linked, which has the game's one copy of this code
__declspec(weak) long long CuePoint::GetTimeCode() const
{
    return m_timecode;
}


long long CuePoint::GetTime(const Segment* pSegment) const
{
    return pSegment->m_pInfo->m_timecodeScale * m_timecode;
}

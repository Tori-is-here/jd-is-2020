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


Cluster* Cluster::Create(Segment* pSegment, const ElementHeader& header)
{
    return new Cluster(pSegment, header);
}


Cluster::Cluster() :
    m_pSegment(NULL),
    m_header(),
    m_pos(0),
    m_timecode(0)
{
}


Cluster::Cluster(Segment* pSegment, const ElementHeader& header) :
    m_pSegment(pSegment),
    m_header(header),
    m_pos(m_header.m_payload),
    m_timecode(-1)
{
}


Cluster::~Cluster()
{
    entries_t::iterator i = m_entries.begin();
    const entries_t::iterator j = m_entries.end();

    for (; i != j; ++i)
        delete *i;
}


long Cluster::Load() const
{
    if (m_timecode >= 0)  //already loaded
        return 0;

    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long total, avail;

    const int status = pReader->Length(&total, &avail);

    if (status < 0)  //error
        return status;

    long long pos = m_pos;

    long long timecode = -1;
    long long new_pos = -1;
    bool bBlock = false;

    for (;;)
    {
        if (pos >= m_header.GetEnd())
            break;

        ElementHeader element;
        const long long result = element.Parse(pReader, pos);

        if (result)
            return static_cast<long>(result);

        if (element.m_id == 0x67)  //TimeCode ID
        {
            if (element.GetEnd() > avail)
                return E_BUFFER_NOT_FULL;

            timecode = UnserializeUInt(
                        pReader, element.m_payload, element.m_size);

            if (timecode < 0)  //error
                return static_cast<long>(timecode);

            new_pos = element.GetEnd();
        }
        else if (element.m_id == 0x20)  //BlockGroup ID
        {
            bBlock = true;
            break;
        }
        else if (element.m_id == 0x23)  //SimpleBlock ID
        {
            bBlock = true;
            break;
        }

        pos += element.GetTotalSize();
    }

    if (timecode < 0)  //no timecode found
        return E_FILE_FORMAT_INVALID;

    if (!bBlock)
        return E_FILE_FORMAT_INVALID;

    m_pos = new_pos;  //designates position just beyond timecode payload
    m_timecode = timecode;

    return 0;
}


long Cluster::Parse() const
{
    const long load_status = Load();

    if (load_status < 0)
        return load_status;

    const long long stop = m_header.GetEnd();

    if ((stop >= 0) && (m_pos >= stop))
        return 1;  //nothing else to do

    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long total, avail;

    const int status = pReader->Length(&total, &avail);

    if (status < 0)  //error
        return status;

    long long pos = m_pos;

    for (;;)
    {
        if ((stop >= 0) && (pos >= stop))
            break;

        ElementHeader element;
        const long long result = element.Parse(pReader, pos);

        if (result)
            return static_cast<long>(result);

        if (element.GetEnd() > avail)
            return E_BUFFER_NOT_FULL;

        Cluster* const this_ = const_cast<Cluster*>(this);

        if (element.m_id == 0x20)  //BlockGroup ID
            return this_->ParseBlockGroup(element);

        if (element.m_id == 0x23)  //SimpleBlock ID
            return this_->ParseSimpleBlock(element);

        pos += element.GetTotalSize();
    }

    m_pos = pos;

    if (!m_entries.empty())  //check the last block
    {
        const BlockEntry* const pLast = m_entries.back();
        const Block* const pBlock = pLast->GetBlock();

        const long long start = pBlock->m_start;

        if ((total >= 0) && (start > total))
            return -1;

        const long long end = start + pBlock->m_size;

        if ((total >= 0) && (end > total))
            return -1;
    }

    return 1;  //no more entries
}


long Cluster::ParseSimpleBlock(const ElementHeader& element)
{
    const long status = CreateBlock(0x23, element.m_payload, element.m_size);

    if (status != 0)
        return status;

    m_pos = element.GetEnd();

    return 0;
}


long Cluster::ParseBlockGroup(const ElementHeader& element)
{
    const long status = CreateBlock(0x20, element.m_payload, element.m_size);

    if (status != 0)
        return status;

    m_pos = element.GetEnd();

    return 0;
}


//The game doesn't use the function that was here. Only the vector function that it calls is left
bool Cluster::IsParsed() const
{
    return m_entries.capacity() != 0;
}


long long Cluster::GetPosition() const
{
    const long long start = m_header.m_start;
    return start - m_pSegment->GetPayload();
}


long long Cluster::GetTimeCode() const
{
    const long status = Load();

    if (status < 0)  //error
        return status;

    return m_timecode;
}


long Cluster::CreateBlock(
    long long id,
    long long pos,   //absolute pos of payload
    long long size)
{
    assert((id == 0x20) || (id == 0x23));  //BlockGroup or SimpleBlock

    if (m_entries.capacity() == 0)  //haven't parsed anything yet
        m_entries.reserve(1024);

    if (id == 0x20)  //BlockGroup ID
        return CreateBlockGroup(pos, size);
    else  //SimpleBlock ID
        return CreateSimpleBlock(pos, size);
}


long Cluster::CreateBlockGroup(
    long long st,
    long long sz)
{
    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long pos = st;
    const long long stop = st + sz;

    //For WebM files, there is a bias towards previous reference times
    //(in order to support alt-ref frames, which refer back to the previous
    //keyframe).  Normally a 0 value is not possible, but here we tenatively
    //allow 0 as the value of a reference frame, with the interpretation
    //that this is a "previous" reference time.

    long long prev = 1;  //nonce
    long long next = 0;  //nonce
    long long duration = -1;  //really, this is unsigned

    long long bpos = -1;
    long long bsize = -1;

    while (pos < stop)
    {
        long len;
        const long long id = ReadUInt(pReader, pos, len);
        assert(id >= 0);  //TODO
        assert((pos + len) <= stop);

        pos += len;  //consume ID

        const long long size = ReadUInt(pReader, pos, len);
        assert(size >= 0);  //TODO
        assert((pos + len) <= stop);

        pos += len;  //consume size

        if (id == 0x21) //Block ID
        {
            if (bpos < 0) //Block ID
            {
                bpos = pos;
                bsize = size;
            }
        }
        else if (id == 0x1B)  //Duration ID
        {
            assert(size <= 8);

            duration = UnserializeUInt(pReader, pos, size);
            assert(duration >= 0);  //TODO
        }
        else if (id == 0x7B)  //ReferenceBlock
        {
            assert(size <= 8);
            const long size_ = static_cast<long>(size);

            long long time;

            long status = UnserializeInt(pReader, pos, size_, time);
            assert(status == 0);  //TODO

            if (time <= 0)  //see note above
                prev = time;

            if (time > 0)  //weird
                next = time;
        }

        pos += size;  //consume payload
        assert(pos <= stop);
    }

    assert(pos == stop);
    assert(bpos >= 0);
    assert(bsize >= 0);

    const long idx = m_entries.size();

    BlockEntry* pEntry = new BlockGroup(
                              this,
                              idx,
                              bpos,
                              bsize,
                              prev,
                              next,
                              duration);

    if (pEntry == NULL)
        return -1;  //generic error

    BlockGroup* const p = static_cast<BlockGroup*>(pEntry);

    const long status = p->Parse();

    if (status == 0)  //success
    {
        m_entries.push_back(pEntry);
        return 0;
    }

    delete pEntry;

    return status;
}


long Cluster::CreateSimpleBlock(
    long long st,
    long long sz)
{
    const long idx = m_entries.size();

    BlockEntry* pEntry = new SimpleBlock(this, idx, st, sz);

    if (pEntry == NULL)
        return -1;  //generic error

    SimpleBlock* const p = static_cast<SimpleBlock*>(pEntry);

    const long status = p->Parse();

    if (status == 0)
    {
        m_entries.push_back(pEntry);
        return 0;
    }

    delete pEntry;

    return status;
}


long Cluster::GetFirst(const BlockEntry*& pFirst) const
{
    if (m_entries.empty())
    {
        const long status = Parse();

        if (status < 0)  //error
        {
            pFirst = NULL;
            return status;
        }

        if (m_entries.empty())  //empty cluster
        {
            pFirst = NULL;
            return 0;
        }
    }

    pFirst = m_entries[0];
    assert(pFirst);

    return 0;  //success
}


long Cluster::GetNext(
    const BlockEntry* pCurr,
    const BlockEntry*& pNext) const
{
    assert(pCurr);

    size_t idx = pCurr->GetIndex();
    assert(idx < m_entries.size());
    assert(m_entries[idx] == pCurr);

    if (idx + 1 >= m_entries.size())
    {
        const long status = Parse();

        if (status < 0)  //error
        {
            pNext = NULL;
            return status;
        }

        if (status > 0)
        {
            pNext = NULL;
            return 0;
        }
    }

    pNext = m_entries[idx + 1];
    assert(pNext);

    return 0;
}


const BlockEntry* Cluster::GetEntry(
    const CuePoint& cp,
    const CuePoint::TrackPosition& tp) const
{
    assert(m_pSegment);

    const long long tc = cp.GetTimeCode();

    if (tp.m_block > 0)
    {
        const long block = static_cast<long>(tp.m_block);
        const long index = block - 1;

        while (index >= static_cast<long>(m_entries.size()))
        {
            const long status = Parse();

            if (status < 0)  //TODO: can this happen?
                return NULL;

            if (status > 0)  //nothing remains to be parsed
                return NULL;
        }

        const BlockEntry* const pEntry = m_entries[index];
        assert(pEntry);

        const Block* const pBlock = pEntry->GetBlock();
        assert(pBlock);

        if ((pBlock->GetTrackNumber() == tp.m_track) &&
            (pBlock->GetTimeCode(this) == tc))
        {
            return pEntry;
        }
    }

    long index = 0;

    for (;;)
    {
        if (index >= static_cast<long>(m_entries.size()))
        {
            const long status = Parse();

            if (status < 0)  //TODO: can this happen?
                return NULL;

            if (status > 0)  //nothing remains to be parsed
                return NULL;
        }

        const BlockEntry* const pEntry = m_entries[index];
        assert(pEntry);

        const Block* const pBlock = pEntry->GetBlock();
        assert(pBlock);

        if (pBlock->GetTrackNumber() != tp.m_track)
        {
            ++index;
            continue;
        }

        const long long tc_ = pBlock->GetTimeCode(this);

        if (tc_ < tc)
        {
            ++index;
            continue;
        }

        if (tc_ > tc)
            return NULL;

        const Tracks* const pTracks = m_pSegment->GetTracks();
        assert(pTracks);

        const long tn = static_cast<long>(tp.m_track);
        const Track* const pTrack = pTracks->GetTrackByNumber(tn);

        if (pTrack == NULL)
            return NULL;

        const long long type = pTrack->GetType();

        if (type == 2)  //audio
            return pEntry;

        if (type != 1)  //not video
            return NULL;

        if (!pBlock->IsKey())
            return NULL;

        return pEntry;
    }
}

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

#include <limits.h>
#include <string.h>

using namespace mkvparser;

Track::Info::Info() :
    nameAsUTF8(NULL),
    codecId(NULL),
    codecNameAsUTF8(NULL)
{
}


Track::Info::~Info()
{
    Clear();
}


void Track::Info::Clear()
{
    Free(nameAsUTF8);
    nameAsUTF8 = NULL;

    Free(codecId);
    codecId = NULL;

    codecPrivate.clear();

    Free(codecNameAsUTF8);
    codecNameAsUTF8 = NULL;
}


int Track::Info::CopyStr(char* Info::*str, Info& dst_) const
{
    if (str == static_cast<char* Info::*>(NULL))
        return -1;

    char*& dst = dst_.*str;

    if (dst)  //should be NULL already
        return -1;

    const char* const src = this->*str;

    if (src == NULL)
        return 0;

    const size_t len = strlen(src);

    dst = static_cast<char*>(Alloc(len + 1));

    if (dst == NULL)
        return -1;

    strcpy(dst, src);

    return 0;
}


int Track::Info::Copy(Info& dst) const
{
    if (&dst == this)
        return 0;

    dst.type = type;
    dst.number = number;
    dst.uid = uid;
    dst.lacing = lacing;
    dst.settings = settings;

    //We now copy the string member variables from src to dst.
    //This involves memory allocation so in principle the operation
    //can fail (indeed, that's why we have Info::Copy), so we must
    //report this to the caller.  An error return from this function
    //therefore implies that the copy was only partially successful.

    if (int status = CopyStr(&Info::nameAsUTF8, dst))
        return status;

    if (int status = CopyStr(&Info::codecId, dst))
        return status;

    if (int status = CopyStr(&Info::codecNameAsUTF8, dst))
        return status;

    dst.codecPrivate = codecPrivate;

    return (dst.codecPrivate.size() == codecPrivate.size()) ? 0 : -1;
}


Track::Track(
    Segment* pSegment,
    long long element_start,
    long long element_size) :
    m_pSegment(pSegment),
    m_element_start(element_start),
    m_element_size(element_size)
{
}


Track::EOSBlock::EOSBlock() :
    BlockEntry(NULL, LONG_MIN)
{
}


BlockEntry::Kind Track::EOSBlock::GetKind() const
{
    return kBlockEOS;
}


const Block* Track::EOSBlock::GetBlock() const
{
    return NULL;
}


Track::~Track()
{
    Info& info = const_cast<Info&>(m_info);
    info.Clear();

    content_encodings_t::iterator i = content_encoding_entries_.begin();
    const content_encodings_t::iterator j = content_encoding_entries_.end();

    for (; i != j; ++i)
        delete *i;
}


long Track::Create(
    Segment* pSegment,
    const Info& info,
    long long element_start,
    long long element_size,
    Track*& pResult)
{
    if (pResult)
        return -1;

    Track* const pTrack = new Track(pSegment, element_start, element_size);

    if (pTrack == NULL)
        return -1;  //generic error

    const int status = info.Copy(pTrack->m_info);

    if (status)  // error
    {
        delete pTrack;
        return status;
    }

    pResult = pTrack;
    return 0;  //success
}


const unsigned char* Track::GetCodecPrivate(size_t& size) const
{
    size = m_info.codecPrivate.size();

    if (size > 0)
        return &m_info.codecPrivate[0];

    return NULL;
}


bool Track::VetEntry(const BlockEntry* pBlockEntry) const
{
    const Block* const pBlock = pBlockEntry->GetBlock();
    assert(pBlock);
    assert(pBlock->GetTrackNumber() == m_info.number);

    // This function is used during a seek to determine whether the
    // frame is a valid seek target.  This default function simply
    // returns true, which means all frames are valid seek targets.
    // It gets overridden by the VideoTrack class, because only video
    // keyframes can be used as seek target.

    return true;
}


long Track::ParseContentEncodingsEntry(long long start, long long size)
{
    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long pos = start;
    const long long stop = start + size;

    while (pos < stop)
    {
        long long id, size;
        long status = ParseElementHeader(pReader, pos, stop, id, size);

        if (status < 0)  //error
            return status;

        //pos now designates start of element
        if (id == 0x2240)  // ContentEncoding ID
        {
            ContentEncoding* const content_encoding = new ContentEncoding();

            if (!content_encoding)
                return -1;

            status = content_encoding->ParseContentEncodingEntry(
                pos, size, pReader);

            if (status)
            {
                delete content_encoding;
                return status;
            }

            content_encoding_entries_.push_back(content_encoding);
        }

        pos += size;  //consume payload
    }

    return 0;
}

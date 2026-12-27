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

Tracks::Tracks(Segment* pSegment, const ElementHeader& header) :
    m_pSegment(pSegment),
    m_header(header)
{
}


Tracks::~Tracks()
{
    tracks_t::iterator i = m_tracks.begin();
    const tracks_t::iterator j = m_tracks.end();

    for (; i != j; ++i)
        delete *i;
}


long Tracks::Parse()
{
    const long long stop = m_header.GetEnd();
    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long pos = m_header.m_payload;

    while (pos < stop)
    {
        ElementHeader element;
        const long long status = element.Parse(pReader, pos);

        if (status)  //error
            return static_cast<long>(status);

        if (element.m_size != 0 && element.m_id == 0x2E)  //TrackEntry ID
        {
            Track* pTrack = NULL;
            const long status = ParseTrackEntry(element, pTrack);

            if (status)
                return status;

            if (pTrack)
                m_tracks.push_back(pTrack);
        }

        pos += element.GetTotalSize();
    }

    return 0;  //success
}


long Tracks::ParseTrackEntry(const ElementHeader& header, Track*& pTrack) const
{
    if (pTrack)
        return -1;

    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long size;
    long long e_start;  //ContentEncodings
    long long e_size;

    long long pos = header.m_payload;
    const long long track_stop = header.GetEnd();

    Track::Info i;

    i.type = 0;
    i.number = 0;
    i.uid = 0;

    Track::Settings v;
    v.start = -1;
    v.size = -1;

    Track::Settings a;
    a.start = -1;
    a.size = -1;

    e_start = -1;
    e_size = -1;

    long long lacing = 1;  //default is true

    while (pos < track_stop)
    {
        ElementHeader element;
        const long long status = element.Parse(pReader, pos);

        if (status)  //error
            return static_cast<long>(status);

        const long long start = element.m_payload;
        size = element.m_size;

        if (size < 0)
            return E_FILE_FORMAT_INVALID;

        switch (element.m_id)
        {
        case 0x60:  // VideoSettings ID
            v.start = start;
            v.size = size;
            break;

        case 0x61:  // AudioSettings ID
            a.start = start;
            a.size = size;
            break;

        case 0x2D80:  // ContentEncodings ID
            e_start = start;
            e_size = size;
            break;

        case 0x33C5:  //Track UID
        {
            if (size > 8)
                return E_FILE_FORMAT_INVALID;

            i.uid = 0;

            long long pos_ = start;
            const long long pos_end = start + size;

            while (pos_ != pos_end)
            {
                unsigned char b;

                const int status = pReader->Read(pos_, 1, &b);

                if (status)
                    return status;

                i.uid <<= 8;
                i.uid |= b;

                ++pos_;
            }

            break;
        }

        case 0x57:  //Track Number
        {
            const long long num = UnserializeUInt(pReader, start, size);

            if ((num <= 0) || (num > 127))
                return E_FILE_FORMAT_INVALID;

            i.number = static_cast<long>(num);
            break;
        }

        case 0x03:  //Track Type
        {
            const long long type = UnserializeUInt(pReader, start, size);

            if ((type <= 0) || (type > 254))
                return E_FILE_FORMAT_INVALID;

            i.type = static_cast<long>(type);
            break;
        }

        case 0x136E:  //Track Name
        {
            const long status = UnserializeString(pReader, start, size, i.nameAsUTF8);

            if (status)
                return status;

            break;
        }

        case 0x06:  //CodecID
        {
            const long status = UnserializeString(pReader, start, size, i.codecId);

            if (status)
                return status;

            break;
        }

        case 0x1C:  //lacing
            lacing = UnserializeUInt(pReader, start, size);

            if ((lacing < 0) || (lacing > 1))
                return E_FILE_FORMAT_INVALID;

            break;

        case 0x23A2:  //Codec Private
        {
            i.codecPrivate.clear();

            const size_t buflen = static_cast<size_t>(size);

            if (buflen)
            {
                i.codecPrivate.reserve(buflen);

                if (i.codecPrivate.capacity() < buflen)
                    return -1;

                i.codecPrivate.resize(buflen);

                const int status = pReader->Read(
                    start, buflen, &i.codecPrivate[0]);

                if (status)
                    return status;
            }

            break;
        }

        case 0x058688:  //Codec Name
        {
            const long status = UnserializeString(pReader, start, size, i.codecNameAsUTF8);

            if (status)
                return status;

            break;
        }

        default:
            break;
        }

        pos += element.GetTotalSize();
    }

    if (i.number <= 0)  //not specified
        return E_FILE_FORMAT_INVALID;

    if (GetTrackByNumber(i.number))
        return E_FILE_FORMAT_INVALID;

    if (i.type <= 0)  //not specified
        return E_FILE_FORMAT_INVALID;

    i.lacing = (lacing > 0) ? true : false;

    if (i.type == Track::kVideo)
    {
        if (v.start < 0)
            return E_FILE_FORMAT_INVALID;

        if (a.start >= 0)
            return E_FILE_FORMAT_INVALID;

        i.settings = v;

        VideoTrack* p = NULL;

        const long long element_start = header.m_start;
        const long long element_size = header.GetTotalSize();

        const long status = VideoTrack::Parse(
            m_pSegment, i, element_start, element_size, p);

        if (status)
            return status;

        pTrack = p;

        if (e_start >= 0)
            pTrack->ParseContentEncodingsEntry(e_start, e_size);
    }
    else if (i.type == Track::kAudio)
    {
        if (a.start < 0)
            return E_FILE_FORMAT_INVALID;

        if (v.start >= 0)
            return E_FILE_FORMAT_INVALID;

        i.settings = a;

        AudioTrack* p = NULL;

        const long long element_start = header.m_start;
        const long long element_size = header.GetTotalSize();

        const long status = AudioTrack::Parse(
            m_pSegment, i, element_start, element_size, p);

        if (status)
            return status;

        pTrack = p;

        if (e_start >= 0)
            pTrack->ParseContentEncodingsEntry(e_start, e_size);
    }
    else
    {
        if (a.start >= 0)
            return E_FILE_FORMAT_INVALID;

        if (v.start >= 0)
            return E_FILE_FORMAT_INVALID;

        if (e_start >= 0)
            return E_FILE_FORMAT_INVALID;

        i.settings.start = -1;
        i.settings.size = 0;

        Track* p = NULL;

        const long long element_start = header.m_start;
        const long long element_size = header.GetTotalSize();

        const long status = Track::Create(
            m_pSegment, i, element_start, element_size, p);

        if (status)
            return status;

        pTrack = p;
    }

    return 0;  //success
}


unsigned long Tracks::GetTracksCount() const
{
    return m_tracks.size();
}


const Track* Tracks::GetTrackByNumber(long tn) const
{
    if (tn < 0)
        return NULL;

    tracks_t::const_iterator i = m_tracks.begin();
    const tracks_t::const_iterator j = m_tracks.end();

    for (; i != j; ++i)
    {
        Track* const pTrack = *i;

        if (pTrack == NULL)
            continue;

        if (tn == pTrack->GetNumber())
            return pTrack;
    }

    return NULL;  //not found
}


const Track* Tracks::GetTrackByIndex(unsigned long idx) const
{
    if (idx >= m_tracks.size())
        return NULL;

    return m_tracks[idx];
}


const Track* Tracks::GetTrackByType(long type) const
{
    tracks_t::const_iterator i = m_tracks.begin();
    const tracks_t::const_iterator j = m_tracks.end();

    for (; i != j; ++i)
    {
        Track* const pTrack = *i;

        if (pTrack == NULL)
            continue;

        if (type == pTrack->GetType())
            return pTrack;
    }

    return NULL;  //not found
}

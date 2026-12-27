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

long long SeekHead::ParseEntry(
    IMkvReader* pReader,
    const ElementHeader& header,
    Entry* pEntry)
{
    if (header.m_size <= 0)
        return E_FILE_FORMAT_INVALID;

    pEntry->element_start = header.m_start;
    pEntry->element_size = header.GetTotalSize();

    long long pos = header.m_payload;
    const long long stop = header.GetEnd();

    //parse the container for the level-1 element ID

    ElementHeader element;
    long long status = element.Parse(pReader, pos);

    if (status)
        return status;

    if (element.m_id != 0x13AB)  //SeekID ID
        return E_FILE_FORMAT_INVALID;

    if (element.GetEnd() > stop)
        return E_FILE_FORMAT_INVALID;

    long len = 0;

    pEntry->id = ReadUInt(pReader, element.m_payload, len);  //payload

    if (pEntry->id <= 0)
        return E_FILE_FORMAT_INVALID;

    pos += element.GetTotalSize();

    status = element.Parse(pReader, pos);

    if (status)
        return status;

    if (element.m_id != 0x13AC)  //SeekPos ID
        return E_FILE_FORMAT_INVALID;

    if (element.GetEnd() > stop)
        return E_FILE_FORMAT_INVALID;

    pEntry->pos = UnserializeUInt(pReader, element.m_payload, element.m_size);

    if (pEntry->pos < 0)
        return E_FILE_FORMAT_INVALID;

    pos += element.GetTotalSize();

    if (pos != stop)
        return E_FILE_FORMAT_INVALID;

    return 0;  //success
}


SeekHead::SeekHead(Segment* pSegment, const ElementHeader& header) :
    m_pSegment(pSegment),
    m_header(header)
{
}


SeekHead::~SeekHead()
{
}


long SeekHead::Parse()
{
    IMkvReader* const pReader = m_pSegment->m_pReader;

    long long pos = m_header.m_payload;
    const long long stop = m_header.GetEnd();

    while (pos < stop)
    {
        ElementHeader element;
        const long long status = element.Parse(pReader, pos);

        if (status)  //error
            return static_cast<long>(status);

        if (element.m_id == 0x0DBB)  //SeekEntry ID
        {
            Entry entry;

            if (ParseEntry(pReader, element, &entry) == 0)
                m_entries.push_back(entry);
        }
        else if (element.m_id == 0x6C)  //Void ID
        {
            VoidElement e;

            e.element_start = element.m_start;
            e.element_size = element.GetTotalSize();

            m_void_elements.push_back(e);
        }

        pos += element.GetTotalSize();
    }

    return 0;
}


int SeekHead::GetCount() const
{
    return static_cast<int>(m_entries.size());
}


const SeekHead::Entry* SeekHead::GetEntry(int idx) const
{
    if (idx < 0)
        return 0;

    if (idx >= static_cast<int>(m_entries.size()))
        return 0;

    return &m_entries[idx];
}

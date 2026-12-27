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

// Reads an ID or a size, and moves pos past it
static long ReadValue(
    IMkvReader* pReader,
    long long& pos,
    long& len,
    long long available,
    long long total,
    long long& value)
{
    if ((pos + 1) > available)
    {
        len = 1;
        return E_BUFFER_NOT_FULL;
    }

    const long long result = GetUIntLength(pReader, pos, len);

    if (result < 0)  //error
        return static_cast<long>(result);

    if (result > 0)  //underflow (weird)
        return E_BUFFER_NOT_FULL;

    if ((total >= 0) && ((pos + len) > total))
        return E_FILE_FORMAT_INVALID;

    if ((pos + len) > available)
        return E_BUFFER_NOT_FULL;

    value = ReadUInt(pReader, pos, len);

    if (value < 0)  //error
        return static_cast<long>(value);

    pos += len;

    return 0;  //success
}


ElementHeader::ElementHeader()
{
    Reset();
}


long long ElementHeader::Parse(IMkvReader* pReader, long long start)
{
    Reset();

    long long total, available;

    const int status = pReader->Length(&total, &available);

    if (status < 0)  //error
        return status;

    if (available < 0)
        return -1;

    if ((total >= 0) && (available > total))
        return -1;

    if ((total >= 0) && (start >= total))
        return E_FILE_FORMAT_INVALID;

    long long pos = start;
    long len;

    long long id = 0;
    long long result = ReadValue(pReader, pos, len, available, total, id);

    if (result)
        return result;

    if (id < 0)
        return id;

    long long size = 0;
    result = ReadValue(pReader, pos, len, available, total, size);

    if (result)
        return result;

    if (size < 0)
        return size;

    m_id = id;
    m_start = start;
    m_payload = pos;
    m_size = size;

    return 0;  //success
}


void ElementHeader::Reset()
{
    m_id = -1;
    m_start = -1;
    m_payload = -1;
    m_size = -1;
}

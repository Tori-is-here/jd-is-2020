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

namespace mkvparser
{

static struct
{
    AllocFunc alloc;
    FreeFunc free;
} s_memory;

void SetMemoryFunctions(AllocFunc alloc, FreeFunc free)
{
    s_memory.alloc = alloc;
    s_memory.free = free;
}

void ResetMemoryFunctions()
{
    s_memory.alloc = NULL;
    s_memory.free = NULL;
}

void* Alloc(size_t size)
{
    if (s_memory.alloc)
        return s_memory.alloc(size);

    return malloc(size);
}

void Free(void* ptr)
{
    if (s_memory.free)
        s_memory.free(ptr);
    else
        free(ptr);
}

}  //end namespace mkvparser

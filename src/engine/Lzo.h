#ifndef ENGINE_LZO_H
#define ENGINE_LZO_H

#include "EngineTypes.h"

namespace engine {

enum LzoResult {
    LzoResult_Ok = 0,
    LzoResult_InputOverrun = -4,
    LzoResult_InputNotConsumed = -8
};

// Uncompresses LZO1X data. It doesn't check for room in out
s32 DecompressLzo(const u8* in, u32 inSize, u8* out, u32* outSize);

}  // namespace engine

#endif  // ENGINE_LZO_H

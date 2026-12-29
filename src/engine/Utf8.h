#ifndef ENGINE_UTF8_H
#define ENGINE_UTF8_H

#include "EngineTypes.h"

namespace engine {

enum Utf8State {
    Utf8State_Accept = 0,  // a character is complete
    Utf8State_Reject = 12
};

// Adds a byte to the character. Returns the new state
u32 DecodeUtf8(u32& state, u32& code, char c);

}  // namespace engine

#endif  // ENGINE_UTF8_H

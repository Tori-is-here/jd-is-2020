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

// What is drawn for bytes that aren't a character
const u32 c_unknownCharacter = 0xFFFD;

// The next character of the text, or 0 at its end
inline u32 ReadCharacter(const char*& text)
{
    if (*text == 0)
        return 0;
    u32 state = Utf8State_Accept, code = 0;
    u32 previous = Utf8State_Accept;
    do
    {
        DecodeUtf8(state, code, *text);
        if (state == Utf8State_Reject)
        {
            state = Utf8State_Accept;
            code = c_unknownCharacter;
            // The byte may be the start of the next one
            if (previous != Utf8State_Accept)
                --text;
        }
        previous = state;
        ++text;
    } while (previous != Utf8State_Accept);
    return code;
}

}  // namespace engine

#endif  // ENGINE_UTF8_H

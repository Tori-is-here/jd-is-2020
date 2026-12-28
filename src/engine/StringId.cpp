#include "StringId.h"

#include "Archive.h"

#include <string.h>

namespace engine {

const u32 StringId::s_invalid = 0xFFFFFFFF;

static inline char ToCapital(char c) { return c < 'a' || c > 'z' ? c : c - ('a' - 'A'); }

// Bob Jenkins' hash "lookup2", which is in the public domain, on capital
// letters
#define MIX(a, b, c) \
    { \
        a -= b; \
        a -= c; \
        a ^= c >> 13; \
        b -= c; \
        b -= a; \
        b ^= a << 8; \
        c -= a; \
        c -= b; \
        c ^= b >> 13; \
        a -= b; \
        a -= c; \
        a ^= c >> 12; \
        b -= c; \
        b -= a; \
        b ^= a << 16; \
        c -= a; \
        c -= b; \
        c ^= b >> 5; \
        a -= b; \
        a -= c; \
        a ^= c >> 3; \
        b -= c; \
        b -= a; \
        b ^= a << 10; \
        c -= a; \
        c -= b; \
        c ^= b >> 15; \
    }

static inline u32 Hash(const char* text, u32 length)
{
    u32 left = length;
    u32 a = 0x9E3779B9;
    u32 b = 0x9E3779B9;
    u32 c = 0;
    while (left >= 12)
    {
        a += ToCapital(text[0]) + (ToCapital(text[1]) << 8) + (ToCapital(text[2]) << 16) + (ToCapital(text[3]) << 24);
        b += ToCapital(text[4]) + (ToCapital(text[5]) << 8) + (ToCapital(text[6]) << 16) + (ToCapital(text[7]) << 24);
        c += ToCapital(text[8]) + (ToCapital(text[9]) << 8) + (ToCapital(text[10]) << 16) + (ToCapital(text[11]) << 24);
        MIX(a, b, c);
        text += 12;
        left -= 12;
    }
    c += length;
    switch (left)
    {
    case 11:
        c += ToCapital(text[10]) << 24;
    case 10:
        c += ToCapital(text[9]) << 16;
    case 9:
        c += ToCapital(text[8]) << 8;
    case 8:
        b += ToCapital(text[7]) << 24;
    case 7:
        b += ToCapital(text[6]) << 16;
    case 6:
        b += ToCapital(text[5]) << 8;
    case 5:
        b += ToCapital(text[4]);
    case 4:
        a += ToCapital(text[3]) << 24;
    case 3:
        a += ToCapital(text[2]) << 16;
    case 2:
        a += ToCapital(text[1]) << 8;
    case 1:
        a += ToCapital(text[0]);
    }
    MIX(a, b, c);
    return c;
}

StringId::StringId(const char* text)
{
    if (text)
        Set(text, strlen(text));
    else
        Set(text, 0);
}

void StringId::Set(const char* text, u32 length)
{
    if (text && length)
        m_id = Hash(text, length);
    else
        m_id = s_invalid;
}

StringId::StringId(const String8& text)
{
    u32 length = text.GetLength();
    const char* data = text.CStr();
    if (data && length)
        m_id = Hash(data, length);
    else
        m_id = s_invalid;
}

void StringId::Serialize(Archive& archive) { archive.Serialize(m_id); }

u32 GetHash(const char* text) { return Hash(text, strlen(text)); }

}  // namespace engine

#include "EngineTypes.h"

#include <stdarg.h>
#include <stdio.h>

namespace engine {

int Format(char* to, size_t size, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    int length = vsnprintf(to, size, format, args);
    va_end(args);
    return length;
}

// Clears whole cache lines first, so that they aren't read
void* CopyMemory(void* to, const void* from, size_t size)
{
    if (size < 0x60)
    {
        const u8* end;
        const u8* end32;
        u8* to8;
        const u8* from8;
        to8 = static_cast<u8*>(to);
        from8 = static_cast<const u8*>(from);
        end = from8 + size;
        end32 = from8 + (size & ~3);
        while (from8 != end32)
        {
            *reinterpret_cast<u32*>(to8) = *reinterpret_cast<const u32*>(from8);
            from8 += 4;
            to8 += 4;
        }
        while (from8 != end)
            *to8++ = *from8++;
        return to;
    }

    u8* aligned;
    u32* to32;
    u8* to8;
    u8* restTo;
    u32 count;
    f64* to64;
    const u8* restFrom;
    u32 rest;
    u32 gap;
    const u8* from8;
    to8 = static_cast<u8*>(to);
    from8 = static_cast<const u8*>(from);
    aligned = reinterpret_cast<u8*>((reinterpret_cast<u32>(to) + 0x1F) & ~0x1F);
    gap = aligned - to8;
    rest = size - gap;
    while (to8 != aligned)
        *to8++ = *from8++;

    if (reinterpret_cast<u32>(from8) & 7)
    {
        count = rest >> 5;
        to32 = reinterpret_cast<u32*>(to8) - 1;
        const u32* from32 = reinterpret_cast<const u32*>(from8) - 1;
        rest -= count * 32;
        for (u32 i = 0; i < count; ++i)
        {
            __dcbz(to32, 4);
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
            *++to32 = *++from32;
        }
        count = rest >> 2;
        for (u32 i = 0; i < count; ++i)
        {
            *++to32 = *++from32;
            rest -= 4;
        }
        restTo = reinterpret_cast<u8*>(to32 + 1);
        restFrom = reinterpret_cast<const u8*>(from32 + 1);
    }
    else
    {
        count = rest >> 5;
        to64 = reinterpret_cast<f64*>(to8) - 1;
        const f64* from64 = reinterpret_cast<const f64*>(from8) - 1;
        for (u32 i = 0; i < count; ++i)
        {
            __dcbz(to64, 8);
            *++to64 = *++from64;
            *++to64 = *++from64;
            *++to64 = *++from64;
            *++to64 = *++from64;
            rest -= 32;
        }
        count = rest >> 3;
        for (u32 i = 0; i < count; ++i)
        {
            *++to64 = *++from64;
            rest -= 8;
        }
        restTo = reinterpret_cast<u8*>(to64 + 1);
        restFrom = reinterpret_cast<const u8*>(from64 + 1);
    }
    --restFrom;
    --restTo;
    for (u32 i = 0; i < rest; ++i)
        *++restTo = *++restFrom;
    return to;
}

void FillMemory(void* to, int value, size_t size)
{
    u32 count;
    u32 aligned;
    f64* to64;
    u32 rotated;
    u32* to32;
    u32 i;
    u32 value32;
    u32 rest;
    u8* to8;
    value32 = static_cast<u8>(value);
    if (value32)
        value32 = (value32 | value32 << 8) | (value32 << 24 | value32 << 16);
    if (size >= 0x40)
    {
        to32 = static_cast<u32*>(to) - 1;
        aligned = (reinterpret_cast<u32>(to) + 0x1F) & ~0x1F;
        count = ((aligned - reinterpret_cast<u32>(to)) >> 2) + 1;
        i = count;
        do
            *++to32 = value32;
        while (--i);
        rest = aligned - reinterpret_cast<u32>(to32);
        size -= (count - 1) * 4;
        rotated = __rlwnm(value32, rest * 8, 0, 31);
        rest = size - rest;
        size = rest >> 5;
        if (size)
        {
            to64 = reinterpret_cast<f64*>(aligned) - 1;
            if (value32)
            {
                union {
                    u32 m_u32[2];
                    f64 m_f64;
                } value64;
                value64.m_u32[1] = rotated;
                value64.m_u32[0] = rotated;
                f64 x = value64.m_f64;
                do
                {
                    __dcbz(to64, 8);
                    *++to64 = x;
                    *++to64 = x;
                    *++to64 = x;
                    *++to64 = x;
                } while (--size);
            }
            else
            {
                do
                {
                    __dcbz(to64, 8);
                    to64 += 4;
                } while (--size);
            }
            to32 = reinterpret_cast<u32*>(to64) + 1;
        }
        else
            to32 = reinterpret_cast<u32*>(aligned) - 1;
        size = rest & 0x1F;
    }
    else
        to32 = static_cast<u32*>(to) - 1;

    count = size >> 2;
    if (count)
    {
        do
            *++to32 = value32;
        while (--count);
    }
    size &= 3;
    to8 = reinterpret_cast<u8*>(to32) + 3;
    if (size)
    {
        do
            *++to8 = value32;
        while (--size);
    }
}

}  // namespace engine

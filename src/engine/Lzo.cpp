#include "Lzo.h"

namespace engine {

// Written from the game's code. The format's description is in the Linux
// kernel's documentation (Documentation/staging/lzo.rst)
s32 DecompressLzo(const u8* in, u32 inSize, u8* out, u32* outSize)
{
    const u8* ip = in;
    const u8* const end = in + inSize;
    u8* op = out;
    const u8* from;
    u32 count;

    *outSize = 0;

    if (*ip > 17)
    {
        count = *ip++ - 17;
        if (count < 4)
            goto fewLiterals;
        do
            *op++ = *ip++;
        while (--count > 0);
        goto afterLiterals;
    }

    for (;;)
    {
        count = *ip++;
        if (count >= 16)
            goto match;

        // Literals
        if (count == 0)
        {
            while (*ip == 0)
            {
                count += 255;
                ++ip;
            }
            count += 15 + *ip++;
        }
        *op++ = *ip++;
        *op++ = *ip++;
        *op++ = *ip++;
        do
            *op++ = *ip++;
        while (--count > 0);

    afterLiterals:
        count = *ip++;
        if (count >= 16)
            goto match;
        from = op - 0x801;
        from -= count >> 2;
        from -= *ip++ << 2;
        *op++ = *from++;
        *op++ = *from++;
        *op++ = *from;
        goto matchDone;

        for (;;)
        {
        match:
            if (count >= 64)
            {
                from = op - 1;
                from -= count >> 2 & 7;
                from -= *ip++ << 3;
                count = (count >> 5) - 1;
                goto copy;
            }
            else if (count >= 32)
            {
                count &= 31;
                if (count == 0)
                {
                    while (*ip == 0)
                    {
                        count += 255;
                        ++ip;
                    }
                    count += 31 + *ip++;
                }
                from = op - 1;
                from -= (ip[0] >> 2) + (ip[1] << 6);
                ip += 2;
            }
            else if (count >= 16)
            {
                from = op;
                from -= (count & 8) << 11;
                count &= 7;
                if (count == 0)
                {
                    while (*ip == 0)
                    {
                        count += 255;
                        ++ip;
                    }
                    count += 7 + *ip++;
                }
                from -= (ip[0] >> 2) + (ip[1] << 6);
                ip += 2;
                if (from == op)
                    goto done;
                from -= 0x4000;
            }
            else
            {
                from = op - 1;
                from -= count >> 2;
                from -= *ip++ << 2;
                *op++ = *from++;
                *op++ = *from;
                goto matchDone;
            }

        copy:
            *op++ = *from++;
            *op++ = *from++;
            do
                *op++ = *from++;
            while (--count > 0);

        matchDone:
            count = ip[-2] & 3;
            if (count == 0)
                break;

        fewLiterals:
            *op++ = *ip++;
            if (count > 1)
            {
                *op++ = *ip++;
                if (count > 2)
                    *op++ = *ip++;
            }
            count = *ip++;
        }
    }

done:
    *outSize = op - out;
    return ip == end ? LzoResult_Ok : (ip < end ? LzoResult_InputNotConsumed : LzoResult_InputOverrun);
}

}  // namespace engine

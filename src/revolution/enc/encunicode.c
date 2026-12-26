#include <revolution/enc.h>

#include "__enc.h"

static u32 ENCiConvertUtf8ToUtf32(const u8* pSrc, s32 length);

ENCResult ENCConvertStringUtf8ToUtf16(u16* pDst, s32* pDstLen, const u8* pSrc, s32* pSrcLen) {
    return ENCConvertStringUtf8ToUtf16Ex(pDst, pDstLen, pSrc, pSrcLen, ENC_BR_KEEP);
}

ENCResult ENCConvertStringUtf8ToUtf16Ex(u16* pDst, s32* pDstLen, const u8* pSrc, s32* pSrcLen, ENCBreakType breakType) {
    s32 srcPos = 0;
    s32 dstPos = 0;
    s32 lineLen;
    u32 c;  // Holds the character first and the size of its sequence later on
    ENCResult result;
    s32 count;
    s32 srcMax = -1;
    s32 dstMax = -1;
    BOOL write = TRUE;
    BOOL limitSrc = TRUE;

    result = ENCiCheckParameters(pDst != NULL, pDstLen, &dstMax, &write, pSrc != NULL, pSrcLen, &srcMax, &limitSrc);

    if (result != ENC_OK) {
        return result;
    }

    // Skip the byte order mark
    if ((srcMax >= 3 || !limitSrc) && pSrc[0] == 0xEF && pSrc[1] == 0xBB && pSrc[2] == 0xBF) {
        srcPos = 3;
        pSrc += 3;
    }

    while (*pSrc != 0 && (srcPos < srcMax || !limitSrc)) {
        s32 breakSize;
        u32 code;

        c = *pSrc;

        if (dstPos >= dstMax && write) {
            result = ENC_ERR_NO_BUF_LEFT;
            break;
        }

        if (breakType > ENC_BR_KEEP) {
            lineLen = ENCiGetBreakLength(c, (srcMax - srcPos > 1 || !limitSrc) ? pSrc[1] : 0);

            if (lineLen > 0) {
                breakSize = ENCiWriteBreak((u8*)pDst, sizeof(u16), breakType, write);

                if (dstMax - dstPos < breakSize && write) {
                    result = ENC_ERR_NO_BUF_LEFT;
                    break;
                }

                pSrc += lineLen;
                srcPos += lineLen;
                dstPos += breakSize;

                if (write) {
                    pDst += breakSize;
                }

                continue;
            }
        }

        if (c < 0x80) {
            if (write) {
                *pDst = c;
                pDst++;
            }

            dstPos++;
            pSrc++;
            srcPos++;
            continue;
        }

        if ((c & 0xE0) == 0xC0) {
            c = 2;
            count = 1;
        } else if ((c & 0xF0) == 0xE0) {
            c = 3;
            count = 1;
        } else if ((c & 0xF8) == 0xF0) {
            c = 4;
            count = 2;
        } else {
            result = ENC_ERR_INVALID_FORMAT;
            break;
        }

        if (srcMax - srcPos < (s32)c && limitSrc) {
            break;
        }

        code = ENCiConvertUtf8ToUtf32(pSrc, c);

        if (code == 0) {
            result = ENC_ERR_INVALID_FORMAT;
            break;
        }

        if (write) {
            if (dstMax - dstPos < count) {
                result = ENC_ERR_NO_BUF_LEFT;
                break;
            }

            if (count == 1) {
                pDst[0] = code;
            }

            if (count == 2) {
                pDst[0] = (code >> 10) + 0xD7C0;
                pDst[1] = (code & 0x3FF) + 0xDC00;
            }

            pDst += count;
        }

        dstPos += count;
        pSrc += c;
        srcPos += c;
    }

    if (pSrcLen != NULL) {
        *pSrcLen = srcPos;
    }

    if (pDstLen != NULL) {
        *pDstLen = dstPos;
    }

    return result;
}

static u32 ENCiConvertUtf8ToUtf32(const u8* pSrc, s32 length) {
    u32 code;
    s32 i;

    switch (length) {
    case 1: {
        code = *pSrc;
        break;
    }

    case 2: {
        code = *pSrc & 0x1F;
        break;
    }

    case 3: {
        code = *pSrc & 0x0F;
        break;
    }

    case 4: {
        code = *pSrc & 0x07;
        break;
    }

    default: {
        return 0;
    }
    }

    for (i = 1; i < length; i++) {
        u32 c = pSrc[i];

        if ((c & 0xC0) != 0x80) {
            return 0;
        }

        code <<= 6;
        code += c & 0x3F;
    }

    return code;
}

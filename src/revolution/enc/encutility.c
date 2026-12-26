#include <revolution/enc.h>
#include <revolution/os.h>
#include <cstring>

#include "__enc.h"

static const char* __ENCVersion = "<< RVL_SDK - ENC \trelease build: Aug 23 2010 17:34:07 (0x4302_145) >>";

static BOOL __ENCRegistered = FALSE;

// Resolves the optional lengths. A negative length means "no limit".
ENCResult ENCiCheckParameters(BOOL hasDst, s32* pDstLen, s32* pDstMax, BOOL* pWrite, BOOL hasSrc, s32* pSrcLen,
                              s32* pSrcMax, BOOL* pLimitSrc) {
    ENCResult result = ENC_OK;

    if (!__ENCRegistered) {
        OSRegisterVersion(__ENCVersion);
        __ENCRegistered = TRUE;
    }

    if (pSrcLen != NULL) {
        *pSrcMax = *pSrcLen;
    } else {
        *pSrcMax = -1;
    }

    if (pDstLen != NULL) {
        *pDstMax = *pDstLen;
    } else {
        *pDstMax = -1;
        result = ENC_ERR_INVALID_PARAM;
    }

    if (!hasSrc) {
        result = ENC_ERR_INVALID_PARAM;
    }

    if (!hasDst) {
        *pWrite = FALSE;
        *pDstMax = -1;
    }

    if (*pSrcMax < 0) {
        *pLimitSrc = FALSE;
    }

    if (result != ENC_OK) {
        *pDstLen = 0;
        *pSrcLen = 0;
    }

    return result;
}

// Returns how many characters the line break at c takes up, or 0
s32 ENCiGetBreakLength(u32 c, u32 next) {
    if (c == '\n') {
        return 1;
    }

    if (c == '\r') {
        return next == '\n' ? 2 : 1;
    }

    return 0;
}

s32 ENCiWriteBreak(u8* pDst, s32 width, ENCBreakType breakType, BOOL write) {
    if (write) {
        memset(pDst, 0, width - 1);

        switch (breakType) {
        case ENC_BR_CRLF: {
            pDst[width - 1] = '\r';
            memset(pDst + width, 0, width - 1);
            pDst[width * 2 - 1] = '\n';
            return 2;
        }

        case ENC_BR_CR: {
            pDst[width - 1] = '\r';
            return 1;
        }

        case ENC_BR_LF: {
            pDst[width - 1] = '\n';
            return 1;
        }
        }
    } else {
        switch (breakType) {
        case ENC_BR_CRLF: {
            return 2;
        }

        case ENC_BR_CR: {
            return 1;
        }

        case ENC_BR_LF: {
            return 1;
        }
        }
    }

    return 0;
}

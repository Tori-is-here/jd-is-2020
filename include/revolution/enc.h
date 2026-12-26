#ifndef _REVOLUTION_ENC_H_
#define _REVOLUTION_ENC_H_

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ENC_OK = 0,
    ENC_ERR_NO_BUF_LEFT = -1,
    ENC_ERR_INVALID_PARAM = -3,
    ENC_ERR_INVALID_FORMAT = -4
} ENCResult;

typedef enum {
    ENC_BR_KEEP,
    ENC_BR_CRLF,
    ENC_BR_CR,
    ENC_BR_LF
} ENCBreakType;

ENCResult ENCConvertStringUtf8ToUtf16(u16* pDst, s32* pDstLen, const u8* pSrc, s32* pSrcLen);
ENCResult ENCConvertStringUtf8ToUtf16Ex(u16* pDst, s32* pDstLen, const u8* pSrc, s32* pSrcLen, ENCBreakType breakType);

#ifdef __cplusplus
}
#endif

#endif

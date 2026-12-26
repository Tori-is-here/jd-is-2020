#ifndef _REVOLUTION_ENC_PRIVATE_H_
#define _REVOLUTION_ENC_PRIVATE_H_

#include <revolution/enc.h>

#ifdef __cplusplus
extern "C" {
#endif

ENCResult ENCiCheckParameters(BOOL hasDst, s32* pDstLen, s32* pDstMax, BOOL* pWrite, BOOL hasSrc, s32* pSrcLen,
                              s32* pSrcMax, BOOL* pLimitSrc);
s32 ENCiGetBreakLength(u32 c, u32 next);
s32 ENCiWriteBreak(u8* pDst, s32 width, ENCBreakType breakType, BOOL write);

#ifdef __cplusplus
}
#endif

#endif

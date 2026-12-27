#include <revolution/ax.h>
#include <revolution/mem.h>
#include <revolution/os.h>

#include "__ax.h"

static s32 __AXBufferAuxA[3][AX_IN_SAMPLES_PER_FRAME * 4] ATTRIBUTE_ALIGN(32);
static s32 __AXBufferAuxB[3][AX_IN_SAMPLES_PER_FRAME * 4] ATTRIBUTE_ALIGN(32);
static s32 __AXBufferAuxC[3][AX_IN_SAMPLES_PER_FRAME * 3] ATTRIBUTE_ALIGN(32);

/* set for each buffer that has to be cleared after a callback was removed */
static u8 __AXClearAuxA[3];
static u8 __AXClearAuxB[3];
static u8 __AXClearAuxC[3];
static AXAuxCallback __AXCallbackAuxA;
static AXAuxCallback __AXCallbackAuxB;
static AXAuxCallback __AXCallbackAuxC;
static void* __AXContextAuxA;
static void* __AXContextAuxB;
static void* __AXContextAuxC;
static s32* __AXAuxADspWrite;
static s32* __AXAuxADspRead;
static s32* __AXAuxBDspWrite;
static s32* __AXAuxBDspRead;
static s32* __AXAuxCDspWrite;
static s32* __AXAuxCDspRead;
static u32 __AXAuxDspWritePosition;
static u32 __AXAuxDspReadPosition;
static u32 __AXAuxCpuReadWritePosition;

void __AXAuxInit(void) {
    int i;
    s32* pA;
    s32* pB;
    s32* pC;

    __AXCallbackAuxA = NULL;
    __AXCallbackAuxB = NULL;
    __AXCallbackAuxC = NULL;
    __AXContextAuxA = NULL;
    __AXContextAuxB = NULL;
    __AXContextAuxC = NULL;
    __AXAuxDspWritePosition = 0;
    __AXAuxDspReadPosition = 1;
    __AXAuxCpuReadWritePosition = 2;

    pA = (s32*)&__AXBufferAuxA;
    pB = (s32*)&__AXBufferAuxB;
    pC = (s32*)&__AXBufferAuxC;

    for (i = 0; i < AX_IN_SAMPLES_PER_FRAME * 3; i++) {
        *(pA) = 0; pA++;
        *(pB) = 0; pB++;
        *(pC) = 0; pC++;
    }

    memset(__AXClearAuxA, 0, sizeof(__AXClearAuxA));
    memset(__AXClearAuxB, 0, sizeof(__AXClearAuxB));
    memset(__AXClearAuxC, 0, sizeof(__AXClearAuxC));
}

void __AXAuxQuit(void) {
    __AXCallbackAuxA = NULL;
    __AXCallbackAuxB = NULL;
    __AXCallbackAuxC = NULL;
}

void __AXGetAuxAInput(u32* p) {
    if (__AXCallbackAuxA) {
        *p = (u32)&__AXBufferAuxA[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxAOutput(u32* p) {
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][0];
}

void __AXGetAuxAInputDpl2(u32* p) {
    *p = (u32)&__AXBufferAuxA[__AXAuxDspWritePosition][AX_IN_SAMPLES_PER_FRAME * 3];
}

void __AXGetAuxAOutputDpl2R(u32* p) {
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME];
}

void __AXGetAuxAOutputDpl2Ls(u32* p) {
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME * 2];
}

void __AXGetAuxAOutputDpl2Rs(u32* p) {
    *p = (u32)&__AXBufferAuxA[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME * 3];
}

void __AXGetAuxBInput(u32* p) {
    if (__AXCallbackAuxB) {
        *p = (u32)&__AXBufferAuxB[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxBOutput(u32* p) {
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][0];
}

void __AXGetAuxBInputDpl2(u32* p) {
    *p = (u32)&__AXBufferAuxB[__AXAuxDspWritePosition][AX_IN_SAMPLES_PER_FRAME * 3];
}

void __AXGetAuxBOutputDpl2R(u32* p) {
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME];
}

void __AXGetAuxBOutputDpl2Ls(u32* p) {
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME * 2];
}

void __AXGetAuxBOutputDpl2Rs(u32* p) {
    *p = (u32)&__AXBufferAuxB[__AXAuxDspReadPosition][AX_IN_SAMPLES_PER_FRAME * 3];
}

void __AXGetAuxCInput(u32* p) {
    if (__AXCallbackAuxC) {
        *p = (u32)&__AXBufferAuxC[__AXAuxDspWritePosition][0];
    } else {
        *p = 0;
    }
}

void __AXGetAuxCOutput(u32* p) {
    *p = (u32)&__AXBufferAuxC[__AXAuxDspReadPosition][0];
}

void __AXProcessAux(void) {
    __AXAuxADspWrite = &__AXBufferAuxA[__AXAuxDspWritePosition][0];
    __AXAuxADspRead = &__AXBufferAuxA[__AXAuxDspReadPosition][0];
    __AXAuxBDspWrite = &__AXBufferAuxB[__AXAuxDspWritePosition][0];
    __AXAuxBDspRead = &__AXBufferAuxB[__AXAuxDspReadPosition][0];
    __AXAuxCDspWrite = &__AXBufferAuxC[__AXAuxDspWritePosition][0];
    __AXAuxCDspRead = &__AXBufferAuxC[__AXAuxDspReadPosition][0];

    if (__AXCallbackAuxA) {
        if (__AXClMode == 2) {
            AX_AUX_DATA_DPL2 auxData;
            auxData.l = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME];
            auxData.ls = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 2];
            auxData.rs = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 3];
            DCInvalidateRange(auxData.l, 0x600);
            __AXCallbackAuxA(&auxData, __AXContextAuxA);
            DCFlushRangeNoSync(auxData.l, 0x600);
        } else {
            AX_AUX_DATA auxData;
            auxData.l = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME];
            auxData.s = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 2];
            DCInvalidateRange(auxData.l, 0x480);
            __AXCallbackAuxA(&auxData, __AXContextAuxA);
            DCFlushRangeNoSync(auxData.l, 0x480);
        }
    } else if (__AXClearAuxA[__AXAuxCpuReadWritePosition]) {
        s32* p = &__AXBufferAuxA[__AXAuxCpuReadWritePosition][0];
        memset(p, 0, sizeof(__AXBufferAuxA[0]));
        DCFlushRange(p, sizeof(__AXBufferAuxA[0]));
        __AXClearAuxA[__AXAuxCpuReadWritePosition] = 0;
    }

    if (__AXCallbackAuxB) {
        if (__AXClMode == 2) {
            AX_AUX_DATA_DPL2 auxData;
            auxData.l = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME];
            auxData.ls = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 2];
            auxData.rs = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 3];
            DCInvalidateRange(auxData.l, 0x600);
            __AXCallbackAuxB(&auxData, __AXContextAuxB);
            DCFlushRangeNoSync(auxData.l, 0x600);
        } else {
            AX_AUX_DATA auxData;
            auxData.l = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][0];
            auxData.r = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME];
            auxData.s = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 2];
            DCInvalidateRange(auxData.l, 0x480);
            __AXCallbackAuxB(&auxData, __AXContextAuxB);
            DCFlushRangeNoSync(auxData.l, 0x480);
        }
    } else if (__AXClearAuxB[__AXAuxCpuReadWritePosition]) {
        s32* p = &__AXBufferAuxB[__AXAuxCpuReadWritePosition][0];
        memset(p, 0, sizeof(__AXBufferAuxB[0]));
        DCFlushRange(p, sizeof(__AXBufferAuxB[0]));
        __AXClearAuxB[__AXAuxCpuReadWritePosition] = 0;
    }

    if (__AXCallbackAuxC && __AXClMode != 2) {
        AX_AUX_DATA auxData;
        auxData.l = &__AXBufferAuxC[__AXAuxCpuReadWritePosition][0];
        auxData.r = &__AXBufferAuxC[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME];
        auxData.s = &__AXBufferAuxC[__AXAuxCpuReadWritePosition][AX_IN_SAMPLES_PER_FRAME * 2];
        DCInvalidateRange(auxData.l, 0x480);
        __AXCallbackAuxC(&auxData, __AXContextAuxC);
        DCFlushRangeNoSync(auxData.l, 0x480);
    } else if (!__AXCallbackAuxC && __AXClearAuxC[__AXAuxCpuReadWritePosition]) {
        s32* p = &__AXBufferAuxC[__AXAuxCpuReadWritePosition][0];
        memset(p, 0, sizeof(__AXBufferAuxC[0]));
        DCFlushRange(p, sizeof(__AXBufferAuxC[0]));
        __AXClearAuxC[__AXAuxCpuReadWritePosition] = 0;
    }

    __AXAuxDspWritePosition += 1;
    __AXAuxDspWritePosition %= 3;
    __AXAuxDspReadPosition += 1;
    __AXAuxDspReadPosition %= 3;
    __AXAuxCpuReadWritePosition += 1;
    __AXAuxCpuReadWritePosition %= 3;
}

void AXRegisterAuxACallback(AXAuxCallback callback, void* context) {
    BOOL old;

    old = OSDisableInterrupts();
    __AXCallbackAuxA = callback;
    __AXContextAuxA = context;

    if (callback == NULL) {
        memset(__AXClearAuxA, 1, sizeof(__AXClearAuxA));
    }

    OSRestoreInterrupts(old);
}

void AXRegisterAuxBCallback(AXAuxCallback callback, void* context) {
    BOOL old;

    old = OSDisableInterrupts();
    __AXCallbackAuxB = callback;
    __AXContextAuxB = context;

    if (callback == NULL) {
        memset(__AXClearAuxB, 1, sizeof(__AXClearAuxB));
    }

    OSRestoreInterrupts(old);
}

void AXRegisterAuxCCallback(AXAuxCallback callback, void* context) {
    BOOL old;

    old = OSDisableInterrupts();
    __AXCallbackAuxC = callback;
    __AXContextAuxC = context;

    if (callback == NULL) {
        memset(__AXClearAuxC, 1, sizeof(__AXClearAuxC));
    }

    OSRestoreInterrupts(old);
}

void AXGetAuxACallback(AXAuxCallback* cbOut, void** contextOut) {
    *cbOut = __AXCallbackAuxA;
    *contextOut = __AXContextAuxA;
}

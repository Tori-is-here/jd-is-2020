#include <revolution/ax.h>
#include <revolution/os.h>

#include "__ax.h"

static u16 __AXCommandList[2][64] ATTRIBUTE_ALIGN(32);

static u32 __AXCommandListPosition;
static u16* __AXClWrite;
u32 __AXClMode;
static u32 __AXCommandListCycles;
static u32 __AXCompressor;
static u16* __AXCompressorTablePtr;
static u16 __AXCompressorRelease;
static u16 __AXMasterVolume;
static u16 __AXAuxAVolume;
static u16 __AXAuxBVolume;
static u16 __AXAuxCVolume;

u32 __AXGetCommandListCycles(void) {
    return __AXCommandListCycles;
}

u32 __AXGetCommandListAddress(void) {
    u32 address;

    address = (u32)&__AXCommandList[__AXCommandListPosition][0];
    __AXCommandListPosition += 1;
    __AXCommandListPosition &= 1;
    __AXClWrite = (void*)&__AXCommandList[__AXCommandListPosition][0];
    return address;
}

static void __AXWriteToCommandList(u16 data) {
    *__AXClWrite = data;
    __AXClWrite++;
}

void __AXNextFrame(void* sbuffer, void* buffer, s16** rmtBuffers) {
    u32 data;
    u16* pCommandList;

    __AXCommandListCycles = 0x1E83;
    pCommandList = __AXClWrite;

    data = __AXGetStudio();
    __AXWriteToCommandList(0);
    __AXWriteToCommandList((u16)(data >> 0x10));
    __AXWriteToCommandList((u16)data);
    __AXCommandListCycles += 0x101E;

    switch (__AXClMode) {
    case 0:
        __AXWriteToCommandList(1);
        __AXWriteToCommandList((u16)((u32)sbuffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)sbuffer);
        __AXCommandListCycles += 0x2DD;
        break;
    case 1:
        __AXWriteToCommandList(2);
        __AXWriteToCommandList((u16)((u32)sbuffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)sbuffer);
        __AXCommandListCycles += 0x33D;
        break;
    case 2:
        __AXWriteToCommandList(3);
        __AXWriteToCommandList((u16)((u32)sbuffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)sbuffer);
        __AXCommandListCycles += 0x39D;
        break;
    }

    data = (u32)__AXGetPBs();
    __AXWriteToCommandList(4);
    __AXWriteToCommandList((u16)(data >> 0x10));
    __AXWriteToCommandList((u16)data);

    if (__AXClMode == 2) {
        __AXGetAuxAInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(8);
            __AXWriteToCommandList(__AXAuxAVolume);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAInputDpl2(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAOutput(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAOutputDpl2R(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAOutputDpl2Ls(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAOutputDpl2Rs(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXCommandListCycles += 0xBDC;
        }

        __AXGetAuxBInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(9);
            __AXWriteToCommandList(__AXAuxBVolume);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBInputDpl2(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBOutput(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBOutputDpl2R(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBOutputDpl2Ls(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBOutputDpl2Rs(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXCommandListCycles += 0xBDC;
        }
    } else {
        __AXGetAuxAInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(5);
            __AXWriteToCommandList(__AXAuxAVolume);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxAOutput(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXCommandListCycles += 0x8BB;
        }

        __AXGetAuxBInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(6);
            __AXWriteToCommandList(__AXAuxBVolume);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxBOutput(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXCommandListCycles += 0x8BB;
        }

        __AXGetAuxCInput(&data);
        if (data != 0) {
            __AXWriteToCommandList(7);
            __AXWriteToCommandList(__AXAuxCVolume);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXGetAuxCOutput(&data);
            __AXWriteToCommandList((u16)(data >> 0x10));
            __AXWriteToCommandList((u16)data);
            __AXCommandListCycles += 0x8BB;
        }
    }

    if (__AXCompressor) {
        __AXWriteToCommandList(0xA);
        __AXWriteToCommandList(0x8000);
        __AXWriteToCommandList(__AXCompressorRelease);
        __AXWriteToCommandList((u16)((u32)__AXCompressorTablePtr >> 0x10));
        __AXWriteToCommandList((u16)(u32)__AXCompressorTablePtr);
        __AXCommandListCycles += 0x73A;
    }

    __AXWriteToCommandList(0xD);
    __AXWriteToCommandList((u16)((u32)rmtBuffers[0] >> 0x10));
    __AXWriteToCommandList((u16)(u32)rmtBuffers[0]);
    __AXWriteToCommandList((u16)((u32)rmtBuffers[1] >> 0x10));
    __AXWriteToCommandList((u16)(u32)rmtBuffers[1]);
    __AXWriteToCommandList((u16)((u32)rmtBuffers[2] >> 0x10));
    __AXWriteToCommandList((u16)(u32)rmtBuffers[2]);
    __AXWriteToCommandList((u16)((u32)rmtBuffers[3] >> 0x10));
    __AXWriteToCommandList((u16)(u32)rmtBuffers[3]);
    __AXCommandListCycles += 0x199;

    if (__AXClMode == 2) {
        __AXWriteToCommandList(0xC);
        __AXWriteToCommandList(__AXMasterVolume);
        __AXWriteToCommandList((u16)((u32)sbuffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)sbuffer);
        __AXWriteToCommandList((u16)((u32)buffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)buffer);
        __AXCommandListCycles += 0x4AB;
    } else {
        __AXWriteToCommandList(0xB);
        __AXWriteToCommandList(__AXMasterVolume);
        __AXWriteToCommandList((u16)((u32)sbuffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)sbuffer);
        __AXWriteToCommandList((u16)((u32)buffer >> 0x10));
        __AXWriteToCommandList((u16)(u32)buffer);
        __AXCommandListCycles += 0x494;
    }

    __AXWriteToCommandList(0xE);
    __AXCommandListCycles += 0x1E;

    DCFlushRange(pCommandList, sizeof(__AXCommandList[0]));
}

void __AXClInit(void) {
    __AXClMode = 0;
    __AXCommandListPosition = 0;
    __AXClWrite = (void*)&__AXCommandList;
    __AXCompressor = 1;
    __AXCompressorTablePtr = __AXCompressorTable;
    __AXCompressorRelease = 10;
    __AXMasterVolume = AX_MAX_VOLUME;
    __AXAuxAVolume = AX_MAX_VOLUME;
    __AXAuxBVolume = AX_MAX_VOLUME;
    __AXAuxCVolume = AX_MAX_VOLUME;
}

void __AXClQuit(void) {}

void AXSetCompressor(u32 i) {
    __AXCompressor = i;
}

u16 AXGetAuxAReturnVolume(void) {
    return __AXAuxAVolume;
}

u16 AXGetAuxBReturnVolume(void) {
    return __AXAuxBVolume;
}

u16 AXGetAuxCReturnVolume(void) {
    return __AXAuxCVolume;
}

void AXSetAuxAReturnVolume(u16 volume) {
    __AXAuxAVolume = volume;
}

void AXSetAuxBReturnVolume(u16 volume) {
    __AXAuxBVolume = volume;
}

void AXSetAuxCReturnVolume(u16 volume) {
    __AXAuxCVolume = volume;
}

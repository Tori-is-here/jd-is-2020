#include <revolution/ax.h>
#include <revolution/ai.h>
#include <revolution/dsp.h>
#include <revolution/os.h>

#include "__ax.h"

AXPROFILE __AXLocalProfile;
static s16 __AXRmtOutBuffer[AX_RMT_CHANNELS][AX_RMT_SAMPLES] ATTRIBUTE_ALIGN(32);
static s32 __AXOutSBuffer[AX_IN_SAMPLES_PER_FRAME * 2] ATTRIBUTE_ALIGN(32);
static s16 __AXOutBuffer[3][AX_IN_SAMPLES_PER_FRAME * 2] ATTRIBUTE_ALIGN(32);
static DSPTaskInfo __AXDSPTask ATTRIBUTE_ALIGN(32);
static u16 __AXDramImage[32] ATTRIBUTE_ALIGN(32);

static volatile u32 __AXOutFrame;
static volatile u32 __AXAiDmaFrame;
static volatile u32 __AXOutDspReady;
static AXCallback __AXUserFrameCallback;
static volatile int __AXDSPInitFlag;
static volatile int __AXDSPDoneFlag;
static u32 __AXDebugSteppingMode;
static OSThreadQueue __AXOutThreadQueue;
static u32 __AXOutputBufferMode;
static s32 __AXRmtBuffLen;
static s32 __AXRmtDspPtr;
static s32 __AXRmtCpuPtr;
static AXCallback __AXExceedCallback; /* called when a frame was too long */

static u32 __AXOutNewFrame(void) {
    s16* rmtBuffers[AX_RMT_CHANNELS];
    u32 cl;
    u32 cycles;
    s32 ptr;
    AXPROFILE* profile;
    u8* src;
    u8* dest;
    u32 i;

    __AXLocalProfile.axFrameStart = OSGetTime();

    cycles = (AX_IN_SAMPLES_PER_FRAME - AIGetDMABytesLeft() / 4) * 3797;

    if (__AXOutputBufferMode == 1) {
        __AXSyncPBs(0);
    } else {
        __AXSyncPBs(0x5F50);
    }

    __AXPrintStudio();
    cl = __AXGetCommandListAddress();

    DSPSendMailToDSP(0xBABE0080);
    do {} while (DSPCheckMailToDSP() != 0);

    DSPSendMailToDSP(cl);
    do {} while (DSPCheckMailToDSP() != 0);

    __AXServiceCallbackStack();
    __AXLocalProfile.auxProcessingStart = OSGetTime();
    __AXProcessAux();
    __AXLocalProfile.auxProcessingEnd = OSGetTime();
    __AXLocalProfile.userCallbackStart = OSGetTime();

    if (__AXUserFrameCallback) {
        __AXUserFrameCallback();
    }

    __AXLocalProfile.userCallbackEnd = OSGetTime();

    rmtBuffers[0] = &__AXRmtOutBuffer[0][__AXRmtDspPtr];
    rmtBuffers[1] = &__AXRmtOutBuffer[1][__AXRmtDspPtr];
    rmtBuffers[2] = &__AXRmtOutBuffer[2][__AXRmtDspPtr];
    rmtBuffers[3] = &__AXRmtOutBuffer[3][__AXRmtDspPtr];

    ptr = __AXRmtDspPtr + AX_SAMPLES_PER_FRAME_RMT;
    if (ptr >= __AXRmtBuffLen) {
        ptr = 0;
    }

    if (__AXRmtCpuPtr >= __AXRmtDspPtr && __AXRmtCpuPtr < __AXRmtDspPtr + AX_SAMPLES_PER_FRAME_RMT) {
        __AXRmtCpuPtr = ptr;
    }

    __AXRmtDspPtr = ptr;

    __AXNextFrame(__AXOutSBuffer, &__AXOutBuffer[__AXOutFrame][0], rmtBuffers);
    __AXOutFrame += 1;

    if (__AXOutputBufferMode == 1) {
        __AXOutFrame %= 3;
    } else {
        __AXOutFrame &= 1;
        AIInitDMA((u32)&__AXOutBuffer[__AXOutFrame][0], sizeof(__AXOutBuffer[0]));
    }

    __AXLocalProfile.axFrameEnd = OSGetTime();
    __AXLocalProfile.axNumVoices = __AXGetNumVoices();
    profile = __AXGetCurrentProfile();

    if (profile) {
        i = sizeof(AXPROFILE);
        dest = (u8*)profile;
        src = (u8*)&__AXLocalProfile;

        while (i != 0) {
            *dest = *src;
            dest++;
            src++;
            i--;
        }
    }

    return cycles;
}

static void __AXOutAiCallback(void) {
    u32 frame;

    if (__AXDSPDoneFlag == 1) {
        return;
    }

    if (__AXOutDspReady == 1) {
        __AXOutDspReady = 0;
        __AXOutNewFrame();
    } else {
        __AXOutDspReady = 2;
        DSPAssertTask(&__AXDSPTask);
    }

    if (__AXOutputBufferMode == 1) {
        AIInitDMA((u32)&__AXOutBuffer[__AXAiDmaFrame][0], sizeof(__AXOutBuffer[0]));

        frame = __AXAiDmaFrame + 1;
        frame %= 3;
        if (frame != __AXOutFrame) {
            __AXAiDmaFrame = frame;
        }
    }
}

static void __AXDSPInitCallback(void* task) {
    __AXDSPInitFlag = 1;
}

static void __AXDSPResumeCallback(void* task) {
    if (__AXOutDspReady == 2) {
        __AXOutDspReady = 0;
        __AXOutNewFrame();

        if (__AXExceedCallback) {
            __AXExceedCallback();
        }
    } else {
        __AXOutDspReady = 1;
    }
}

static void __AXDSPDoneCallback(void* task) {
    __AXDSPDoneFlag = 1;
    OSWakeupThread(&__AXOutThreadQueue);
}

static void __AXDSPRequestCallback(void* task) {}

static void __AXOutInitDSP(void) {
    __AXDSPTask.iram_mmem_addr = axDspSlave;
    __AXDSPTask.iram_length = axDspSlaveLength;
    __AXDSPTask.iram_addr = 0;
    __AXDSPTask.dram_mmem_addr = __AXDramImage;
    __AXDSPTask.dram_length = sizeof(__AXDramImage);
    __AXDSPTask.dram_addr = 0xCD2;
    __AXDSPTask.dsp_init_vector = axDspInitVector;
    __AXDSPTask.dsp_resume_vector = axDspResumeVector;
    __AXDSPTask.init_cb = __AXDSPInitCallback;
    __AXDSPTask.res_cb = __AXDSPResumeCallback;
    __AXDSPTask.done_cb = __AXDSPDoneCallback;
    __AXDSPTask.req_cb = __AXDSPRequestCallback;
    __AXDSPTask.priority = 0;
    __AXDSPInitFlag = 0;
    __AXDSPDoneFlag = 0;

    OSInitThreadQueue(&__AXOutThreadQueue);
    if (DSPCheckInit() == 0) {
        DSPInit();
    }

    DSPAddTask(&__AXDSPTask);
    do {} while (__AXDSPInitFlag == 0);
}

void __AXOutInit(u32 outputBufferMode) {
    s16* rmtBuffers[AX_RMT_CHANNELS];

    __AXOutFrame = 0;
    __AXAiDmaFrame = 0;
    __AXOutputBufferMode = outputBufferMode;
    __AXDebugSteppingMode = 0;

    {
        u32* p = (u32*)&__AXOutBuffer;
        int i;
        for (i = 0; i < sizeof(__AXOutBuffer) / 4; i++) {
            *p = 0;
            p++;
        }
    }
    DCFlushRange(__AXOutBuffer, sizeof(__AXOutBuffer));

    {
        u32* p = (u32*)&__AXOutSBuffer;
        int i;
        for (i = 0; i < sizeof(__AXOutSBuffer) / 4; i++) {
            *p = 0;
            p++;
        }
    }
    DCFlushRange(__AXOutSBuffer, sizeof(__AXOutSBuffer));

    {
        u32* p = (u32*)&__AXRmtOutBuffer;
        int i;
        for (i = 0; i < sizeof(__AXRmtOutBuffer) / 4; i++) {
            *p = 0;
            p++;
        }
    }
    DCFlushRange(__AXRmtOutBuffer, sizeof(__AXRmtOutBuffer));

    __AXOutInitDSP();
    AIRegisterDMACallback(__AXOutAiCallback);

    rmtBuffers[0] = &__AXRmtOutBuffer[0][0];
    rmtBuffers[1] = &__AXRmtOutBuffer[1][0];
    rmtBuffers[2] = &__AXRmtOutBuffer[2][0];
    rmtBuffers[3] = &__AXRmtOutBuffer[3][0];

    __AXRmtCpuPtr = AX_SAMPLES_PER_FRAME_RMT;
    __AXRmtDspPtr = AX_SAMPLES_PER_FRAME_RMT;
    __AXRmtBuffLen = AX_RMT_SAMPLES;

    if (__AXOutputBufferMode == 1) {
        __AXNextFrame(__AXOutSBuffer, &__AXOutBuffer[2][0], rmtBuffers);
    } else {
        __AXNextFrame(__AXOutSBuffer, &__AXOutBuffer[1][0], rmtBuffers);
    }

    __AXOutDspReady = 1;
    __AXUserFrameCallback = NULL;

    if (__AXOutputBufferMode == 1) {
        AIInitDMA((u32)&__AXOutBuffer[__AXAiDmaFrame][0], sizeof(__AXOutBuffer[0]));
        __AXAiDmaFrame++;
    } else {
        AIInitDMA((u32)&__AXOutBuffer[__AXOutFrame][0], sizeof(__AXOutBuffer[0]));
    }

    AIStartDMA();
    __AXExceedCallback = NULL;
}

void __AXOutQuit(void) {
    BOOL old;

    old = OSDisableInterrupts();
    __AXUserFrameCallback = NULL;
    DSPCancelTask(&__AXDSPTask);
    OSSleepThread(&__AXOutThreadQueue);
    AIRegisterDMACallback(NULL);
    AIStopDMA();
    __AXExceedCallback = NULL;
    OSRestoreInterrupts(old);
}

AXCallback AXRegisterCallback(AXCallback callback) {
    AXCallback oldCB;
    BOOL old;

    oldCB = __AXUserFrameCallback;
    old = OSDisableInterrupts();
    __AXUserFrameCallback = callback;
    OSRestoreInterrupts(old);

    return oldCB;
}

static s32 __AXRmtGetSamplesLeft(void) {
    s32 samples;

    samples = __AXRmtDspPtr - AX_SAMPLES_PER_FRAME_RMT * 2;
    if (samples < 0) {
        samples += __AXRmtBuffLen;
    }

    samples -= __AXRmtCpuPtr;
    if (samples < 0) {
        samples += __AXRmtBuffLen;
    }

    return samples;
}

s32 AXRmtGetSamples(s32 chan, s16* p, s32 samples) {
    s32 i;
    s32 ptr;
    s32 left;

    left = __AXRmtGetSamplesLeft();
    left = samples > left ? left : samples;
    ptr = __AXRmtCpuPtr;

    for (i = 0; i < left; i++) {
        *p++ = __AXRmtOutBuffer[chan][ptr++];
        if (ptr >= __AXRmtBuffLen) {
            ptr = 0;
        }
    }

    DCInvalidateRange(&__AXRmtOutBuffer[chan][0], __AXRmtBuffLen * sizeof(s16));
    return left;
}

s32 AXRmtAdvancePtr(s32 samples) {
    s32 left;

    left = __AXRmtGetSamplesLeft();
    if (samples > left) {
        samples = left;
    }

    __AXRmtCpuPtr += samples;
    if (__AXRmtCpuPtr >= __AXRmtBuffLen) {
        __AXRmtCpuPtr -= __AXRmtBuffLen;
    }

    return samples;
}

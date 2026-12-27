#ifndef _REVOLUTION_AX_INTERNAL_H_
#define _REVOLUTION_AX_INTERNAL_H_

#include <revolution/ax.h>
#include <revolution/dsp.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AX_IN_SAMPLES_PER_FRAME 96
#define AX_RMT_CHANNELS         4
#define AX_RMT_SAMPLES          180

// AXAlloc
AXVPB* __AXGetStackHead(u32 priority);
void __AXServiceCallbackStack(void);
void __AXAllocInit(void);
void __AXAllocQuit(void);
void __AXPushFreeStack(AXVPB* p);
void __AXPushCallbackStack(AXVPB* p);
void __AXRemoveFromStack(AXVPB* p);

// AXAux
void __AXAuxInit(void);
void __AXAuxQuit(void);
void __AXGetAuxAInput(u32* p);
void __AXGetAuxAOutput(u32* p);
void __AXGetAuxAInputDpl2(u32* p);
void __AXGetAuxAOutputDpl2R(u32* p);
void __AXGetAuxAOutputDpl2Ls(u32* p);
void __AXGetAuxAOutputDpl2Rs(u32* p);
void __AXGetAuxBInput(u32* p);
void __AXGetAuxBOutput(u32* p);
void __AXGetAuxBInputDpl2(u32* p);
void __AXGetAuxBOutputDpl2R(u32* p);
void __AXGetAuxBOutputDpl2Ls(u32* p);
void __AXGetAuxBOutputDpl2Rs(u32* p);
void __AXGetAuxCInput(u32* p);
void __AXGetAuxCOutput(u32* p);
void __AXProcessAux(void);

// AXCL
extern u32 __AXClMode;

u32 __AXGetCommandListCycles(void);
u32 __AXGetCommandListAddress(void);
void __AXNextFrame(void* sbuffer, void* buffer, s16** rmtBuffers);
void __AXClInit(void);
void __AXClQuit(void);

// AXComp
extern u16 __AXCompressorTable[2016];

// AXOut
void __AXOutInit(u32 outputBufferMode);
void __AXOutQuit(void);

// AXProf
AXPROFILE* __AXGetCurrentProfile(void);

// AXSPB
u32 __AXGetStudio(void);
void __AXPrintStudio(void);
void __AXSPBInit(void);
void __AXSPBQuit(void);
void __AXDepopVoice(AXPB* p);

// AXVPB
u32 __AXGetNumVoices(void);
void __AXSyncPBs(u32 lessDspCycles);
AXPB* __AXGetPBs(void);
void __AXSetPBDefault(AXVPB* p);
void __AXVPBInit(void);
void __AXVPBInitSpecifyMem(u32 nVoices, void* pMemory);
void __AXVPBQuit(void);

// DSPCode
extern u16 axDspInitVector;
extern u16 axDspResumeVector;
extern u16 axDspSlaveLength;
extern u16 axDspSlave[];

#ifdef __cplusplus
}
#endif

#endif // _REVOLUTION_AX_INTERNAL_H_

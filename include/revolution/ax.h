#ifndef _REVOLUTION_AX_H_
#define _REVOLUTION_AX_H_

#include <revolution/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AX_SAMPLE_RATE 32000
#define AX_SAMPLES_PER_FRAME 96
#define AX_SAMPLE_DEPTH_BYTES sizeof(u32)
#define AX_SAMPLES_PER_FRAME_RMT 18
#define AX_FRAME_SIZE (AX_SAMPLES_PER_FRAME * AX_SAMPLE_DEPTH_BYTES)
#define AX_MAX_VOLUME 32768

#define AX_VOICE_STOP 0
#define AX_VOICE_RUN  1

typedef struct _AXPBMIX {
    /* 0x00 */ u16 vL;
    /* 0x02 */ u16 vDeltaL;
    /* 0x04 */ u16 vR;
    /* 0x06 */ u16 vDeltaR;
    /* 0x08 */ u16 vAuxAL;
    /* 0x0A */ u16 vDeltaAuxAL;
    /* 0x0C */ u16 vAuxAR;
    /* 0x0E */ u16 vDeltaAuxAR;
    /* 0x10 */ u16 vAuxBL;
    /* 0x12 */ u16 vDeltaAuxBL;
    /* 0x14 */ u16 vAuxBR;
    /* 0x16 */ u16 vDeltaAuxBR;
    /* 0x18 */ u16 vAuxCL;
    /* 0x1A */ u16 vDeltaAuxCL;
    /* 0x1C */ u16 vAuxCR;
    /* 0x1E */ u16 vDeltaAuxCR;
    /* 0x20 */ u16 vS;
    /* 0x22 */ u16 vDeltaS;
    /* 0x24 */ u16 vAuxAS;
    /* 0x26 */ u16 vDeltaAuxAS;
    /* 0x28 */ u16 vAuxBS;
    /* 0x2A */ u16 vDeltaAuxBS;
    /* 0x2C */ u16 vAuxCS;
    /* 0x2E */ u16 vDeltaAuxCS;
} AXPBMIX;

typedef struct _AXPBITD {
    /* 0x00 */ u16 flag;
    /* 0x02 */ u16 bufferHi;
    /* 0x04 */ u16 bufferLo;
    /* 0x06 */ u16 shiftL;
    /* 0x08 */ u16 shiftR;
    /* 0x0A */ u16 targetShiftL;
    /* 0x0C */ u16 targetShiftR;
} AXPBITD;

typedef struct _AXPBUPDATE {
    /* 0x00 */ u16 updNum[5];
    /* 0x0A */ u16 dataHi;
    /* 0x0C */ u16 dataLo;
} AXPBUPDATE;

typedef struct _AXPBDPOP {
    /* 0x00 */ s16 aL;
    /* 0x02 */ s16 aAuxAL;
    /* 0x04 */ s16 aAuxBL;
    /* 0x06 */ s16 aAuxCL;
    /* 0x08 */ s16 aR;
    /* 0x0A */ s16 aAuxAR;
    /* 0x0C */ s16 aAuxBR;
    /* 0x0E */ s16 aAuxCR;
    /* 0x10 */ s16 aS;
    /* 0x12 */ s16 aAuxAS;
    /* 0x14 */ s16 aAuxBS;
    /* 0x16 */ s16 aAuxCS;
} AXPBDPOP;

typedef struct _AXPBVE {
    /* 0x00 */ u16 currentVolume;
    /* 0x02 */ s16 currentDelta;
} AXPBVE;

typedef struct _AXPBFIR {
    /* 0x00 */ u16 numCoefs;
    /* 0x02 */ u16 coefsHi;
    /* 0x04 */ u16 coefsLo;
} AXPBFIR;

typedef struct _AXPBADDR {
    /* 0x00 */ u16 loopFlag;
    /* 0x02 */ u16 format;
    /* 0x04 */ u16 loopAddressHi;
    /* 0x06 */ u16 loopAddressLo;
    /* 0x08 */ u16 endAddressHi;
    /* 0x0A */ u16 endAddressLo;
    /* 0x0C */ u16 currentAddressHi;
    /* 0x0E */ u16 currentAddressLo;
} AXPBADDR;

typedef struct _AXPBADPCM {
    /* 0x00 */ u16 a[8][2];
    /* 0x20 */ u16 gain;
    /* 0x22 */ u16 pred_scale;
    /* 0x24 */ u16 yn1;
    /* 0x26 */ u16 yn2;
} AXPBADPCM;

typedef struct _AXPBSRC {
    /* 0x00 */ u16 ratioHi;
    /* 0x02 */ u16 ratioLo;
    /* 0x04 */ u16 currentAddressFrac;
    /* 0x06 */ u16 last_samples[4];
} AXPBSRC;

typedef struct _AXPBADPCMLOOP {
    /* 0x00 */ u16 loop_pred_scale;
    /* 0x02 */ u16 loop_yn1;
    /* 0x04 */ u16 loop_yn2;
} AXPBADPCMLOOP;

typedef struct _AXPBLPF {
    u16 on;
    u16 yn1;
    u16 a0;
    u16 b0;
} AXPBLPF;

typedef struct _AXPBRMTMIX {
    /* 0x0 */ u16 vMain0;
    /* 0x2 */ u16 vDeltaMain0;
    /* 0x4 */ u16 vAux0;
    /* 0x6 */ u16 vDeltaAux0;
    /* 0x8 */ u16 vMain1;
    /* 0xA */ u16 vDeltaMain1;
    /* 0xC */ u16 vAux1;
    /* 0xE */ u16 vDeltaAux1;
    /* 0x10 */ u16 vMain2;
    /* 0x12 */ u16 vDeltaMain2;
    /* 0x14 */ u16 vAux2;
    /* 0x16 */ u16 vDeltaAux2;
    /* 0x18 */ u16 vMain3;
    /* 0x1A */ u16 vDeltaMain3;
    /* 0x1C */ u16 vAux3;
    /* 0x1E */ u16 vDeltaAux3;
} AXPBRMTMIX;

typedef struct _AXPBBIQUAD {
    /* 0x0 */ u16 on;
    /* 0x2 */ u16 xn1;
    /* 0x4 */ u16 xn2;
    /* 0x6 */ u16 yn1;
    /* 0x8 */ u16 yn2;
    /* 0xA */ u16 b0;
    /* 0xC */ u16 b1;
    /* 0xE */ u16 b2;
    /* 0x10 */ u16 a1;
    /* 0x12 */ u16 a2;
} AXPBBIQUAD;

typedef union __AXPBRMTIIR {
    AXPBLPF lpf;
    AXPBBIQUAD biquad;
} AXPBRMTIIR;

typedef struct _AXPBRMTDPOP {
    /* 0x00 */ s16 aMain0;
    /* 0x02 */ s16 aMain1;
    /* 0x04 */ s16 aMain2;
    /* 0x06 */ s16 aMain3;
    /* 0x08 */ s16 aAux0;
    /* 0x0A */ s16 aAux1;
    /* 0x0C */ s16 aAux2;
    /* 0x0E */ s16 aAux3;
} AXPBRMTDPOP;

typedef struct _AXPBRMTSRC {
    /* 0x0 */ u16 currentAddressFrac;
    /* 0x2 */ u16 last_samples[4];
} AXPBRMTSRC;

typedef struct _AXPB {
    /* 0x000 */ u16 nextHi;
    /* 0x002 */ u16 nextLo;
    /* 0x004 */ u16 currHi;
    /* 0x006 */ u16 currLo;
    /* 0x008 */ u16 srcSelect;
    /* 0x00A */ u16 coefSelect;
    /* 0x00C */ u32 mixerCtrl;
    /* 0x010 */ u16 state;
    /* 0x012 */ u16 type;
    /* 0x014 */ AXPBMIX mix;
    /* 0x044 */ AXPBITD itd;
    /* 0x052 */ AXPBDPOP dpop;
    /* 0x06A */ AXPBVE ve;
    /* 0x06E */ AXPBADDR addr;
    /* 0x07E */ AXPBADPCM adpcm;
    /* 0x0A6 */ AXPBSRC src;
    /* 0x0B4 */ AXPBADPCMLOOP adpcmLoop;
    /* 0x0BA */ AXPBLPF lpf;
    /* 0x0C2 */ AXPBBIQUAD biquad;
    /* 0x0D6 */ u16 rmtOn;
    /* 0x0D8 */ u16 rmtMixerCtrl;
    /* 0x0DA */ AXPBRMTMIX rmtMix;
    /* 0x0FA */ AXPBRMTDPOP rmtDpop;
    /* 0x10A */ AXPBRMTSRC rmtSrc;
    /* 0x114 */ AXPBRMTIIR rmtIIR;
    /* 0x128 */ u16 pad[12];
} AXPB;

typedef struct _AXVPB {
    /* 0x000 */ void* next;
    /* 0x004 */ void* prev;
    /* 0x008 */ void* next1;
    /* 0x00C */ u32 priority;
    /* 0x010 */ void (*callback)(void*);
    /* 0x014 */ u32 userContext;
    /* 0x018 */ u32 index;
    /* 0x01C */ u32 sync;
    /* 0x020 */ u32 depop;
    /* 0x024 */ void* itdBuffer;
    /* 0x028 */ AXPB pb;
} AXVPB;

typedef struct _AXPBITDBUFFER {
    /* 0x00 */ s16 data[32];
} AXPBITDBUFFER;

typedef struct _AXSPB {
    /* 0x00 */ u16 dpopLHi;
    /* 0x02 */ u16 dpopLLo;
    /* 0x04 */ s16 dpopLDelta;
    /* 0x06 */ u16 dpopRHi;
    /* 0x08 */ u16 dpopRLo;
    /* 0x0A */ s16 dpopRDelta;
    /* 0x0C */ u16 dpopSHi;
    /* 0x0E */ u16 dpopSLo;
    /* 0x10 */ s16 dpopSDelta;
    /* 0x12 */ u16 dpopALHi;
    /* 0x14 */ u16 dpopALLo;
    /* 0x16 */ s16 dpopALDelta;
    /* 0x18 */ u16 dpopARHi;
    /* 0x1A */ u16 dpopARLo;
    /* 0x1C */ s16 dpopARDelta;
    /* 0x1E */ u16 dpopASHi;
    /* 0x20 */ u16 dpopASLo;
    /* 0x22 */ s16 dpopASDelta;
    /* 0x24 */ u16 dpopBLHi;
    /* 0x26 */ u16 dpopBLLo;
    /* 0x28 */ s16 dpopBLDelta;
    /* 0x2A */ u16 dpopBRHi;
    /* 0x2C */ u16 dpopBRLo;
    /* 0x2E */ s16 dpopBRDelta;
    /* 0x30 */ u16 dpopBSHi;
    /* 0x32 */ u16 dpopBSLo;
    /* 0x34 */ s16 dpopBSDelta;
    /* 0x36 */ u16 dpopCLHi;
    /* 0x38 */ u16 dpopCLLo;
    /* 0x3A */ s16 dpopCLDelta;
    /* 0x3C */ u16 dpopCRHi;
    /* 0x3E */ u16 dpopCRLo;
    /* 0x40 */ s16 dpopCRDelta;
    /* 0x42 */ u16 dpopCSHi;
    /* 0x44 */ u16 dpopCSLo;
    /* 0x46 */ s16 dpopCSDelta;
    /* 0x48 */ u16 dpopMain0Hi;
    /* 0x4A */ u16 dpopMain0Lo;
    /* 0x4C */ s16 dpopMain0Delta;
    /* 0x4E */ u16 dpopAux0Hi;
    /* 0x50 */ u16 dpopAux0Lo;
    /* 0x52 */ s16 dpopAux0Delta;
    /* 0x54 */ u16 dpopMain1Hi;
    /* 0x56 */ u16 dpopMain1Lo;
    /* 0x58 */ s16 dpopMain1Delta;
    /* 0x5A */ u16 dpopAux1Hi;
    /* 0x5C */ u16 dpopAux1Lo;
    /* 0x5E */ s16 dpopAux1Delta;
    /* 0x60 */ u16 dpopMain2Hi;
    /* 0x62 */ u16 dpopMain2Lo;
    /* 0x64 */ s16 dpopMain2Delta;
    /* 0x66 */ u16 dpopAux2Hi;
    /* 0x68 */ u16 dpopAux2Lo;
    /* 0x6A */ s16 dpopAux2Delta;
    /* 0x6C */ u16 dpopMain3Hi;
    /* 0x6E */ u16 dpopMain3Lo;
    /* 0x70 */ s16 dpopMain3Delta;
    /* 0x72 */ u16 dpopAux3Hi;
    /* 0x74 */ u16 dpopAux3Lo;
    /* 0x76 */ s16 dpopAux3Delta;
} AXSPB;

typedef struct _AXPROFILE {
    /* 0x00 */ u64 axFrameStart;
    /* 0x08 */ u64 auxProcessingStart;
    /* 0x10 */ u64 auxProcessingEnd;
    /* 0x18 */ u64 userCallbackStart;
    /* 0x20 */ u64 userCallbackEnd;
    /* 0x28 */ u64 axFrameEnd;
    /* 0x30 */ u32 axNumVoices;
} AXPROFILE;

typedef struct AX_AUX_DATA {
    /* 0x00 */ s32* l;
    /* 0x00 */ s32* r;
    /* 0x00 */ s32* s;
} AX_AUX_DATA;

typedef struct AX_AUX_DATA_DPL2 {
    /* 0x00 */ s32* l;
    /* 0x00 */ s32* r;
    /* 0x00 */ s32* ls;
    /* 0x00 */ s32* rs;
} AX_AUX_DATA_DPL2;

typedef void (*AXCallback)();
typedef void (*AXAuxCallback)(void* chans, void* context);

#define AX_DSP_SLAVE_LENGTH 0xF80
#define AX_MAX_VOICES 96

#define AX_SRC_TYPE_NONE     0
#define AX_SRC_TYPE_LINEAR   1
#define AX_SRC_TYPE_4TAP_8K  2
#define AX_SRC_TYPE_4TAP_12K 3
#define AX_SRC_TYPE_4TAP_16K 4

// sync flags
#define AX_SYNC_FLAG_COPYSELECT       (1 << 0)
#define AX_SYNC_FLAG_COPYMXRCTRL      (1 << 1)
#define AX_SYNC_FLAG_COPYSTATE        (1 << 2)
#define AX_SYNC_FLAG_COPYTYPE         (1 << 3)
#define AX_SYNC_FLAG_COPYAXPBMIX      (1 << 4)
#define AX_SYNC_FLAG_COPYITD          (1 << 5)
#define AX_SYNC_FLAG_COPYTSHIFT       (1 << 6)
#define AX_SYNC_FLAG_COPYDPOP         (1 << 7)
#define AX_SYNC_FLAG_COPYVOL          (1 << 8)
#define AX_SYNC_FLAG_COPYSWAPVOL      (1 << 9)
#define AX_SYNC_FLAG_COPYADDR         (1 << 10)
#define AX_SYNC_FLAG_COPYLOOP         (1 << 11)
#define AX_SYNC_FLAG_COPYLOOPADDR     (1 << 12)
#define AX_SYNC_FLAG_COPYENDADDR      (1 << 13)
#define AX_SYNC_FLAG_COPYCURADDR      (1 << 14)
#define AX_SYNC_FLAG_COPYADPCM        (1 << 15)
#define AX_SYNC_FLAG_COPYSRC          (1 << 16)
#define AX_SYNC_FLAG_COPYRATIO        (1 << 17)
#define AX_SYNC_FLAG_COPYADPCMLOOP    (1 << 18)
#define AX_SYNC_FLAG_COPYLPF          (1 << 19)
#define AX_SYNC_FLAG_COPYLPFCOEFS     (1 << 20)
#define AX_SYNC_FLAG_COPYBIQUAD       (1 << 21)
#define AX_SYNC_FLAG_COPYBIQUADCOEFS  (1 << 22)
#define AX_SYNC_FLAG_COPYRMTON        (1 << 23)
#define AX_SYNC_FLAG_COPYRMTMXRCTRL   (1 << 24)
#define AX_SYNC_FLAG_COPYRMTMIX       (1 << 25)
#define AX_SYNC_FLAG_COPYRMTDPOP      (1 << 26)
#define AX_SYNC_FLAG_COPYRMTSRC       (1 << 27)
#define AX_SYNC_FLAG_COPYRMTIIR       (1 << 28)
#define AX_SYNC_FLAG_COPYRMTIIRLPFCOEFS    (1 << 29)
#define AX_SYNC_FLAG_COPYRMTIIRBIQUADCOEFS (1 << 30)
#define AX_SYNC_FLAG_COPYALL          (1 << 31)

// Names used by the Home Button Menu library
#define AX_VPB_SYNC_FLAG_SRC_TYPE          AX_SYNC_FLAG_COPYSELECT
#define AX_VPB_SYNC_FLAG_MIXER_CTRL        AX_SYNC_FLAG_COPYMXRCTRL
#define AX_VPB_SYNC_FLAG_STATE             AX_SYNC_FLAG_COPYSTATE
#define AX_VPB_SYNC_FLAG_MIX               AX_SYNC_FLAG_COPYAXPBMIX
#define AX_VPB_SYNC_FLAG_VE                AX_SYNC_FLAG_COPYVOL
#define AX_VPB_SYNC_FLAG_ADDR              AX_SYNC_FLAG_COPYADDR
#define AX_VPB_SYNC_FLAG_ADDR_LOOP_FLAG    AX_SYNC_FLAG_COPYLOOP
#define AX_VPB_SYNC_FLAG_ADDR_LOOP_ADDR    AX_SYNC_FLAG_COPYLOOPADDR
#define AX_VPB_SYNC_FLAG_ADDR_END_ADDR     AX_SYNC_FLAG_COPYENDADDR
#define AX_VPB_SYNC_FLAG_ADDR_CURRENT_ADDR AX_SYNC_FLAG_COPYCURADDR
#define AX_VPB_SYNC_FLAG_ADPCM             AX_SYNC_FLAG_COPYADPCM
#define AX_VPB_SYNC_FLAG_SRC               AX_SYNC_FLAG_COPYSRC
#define AX_VPB_SYNC_FLAG_SRC_RATIO         AX_SYNC_FLAG_COPYRATIO
#define AX_VPB_SYNC_FLAG_ADPCM_LOOP        AX_SYNC_FLAG_COPYADPCMLOOP
#define AX_VPB_SYNC_FLAG_RMT_MIXER_CTRL    AX_SYNC_FLAG_COPYRMTMXRCTRL
#define AX_VPB_SYNC_FLAG_RMT_MIX           AX_SYNC_FLAG_COPYRMTMIX

// Mixer channel flags: left, right, their ramp, surround, its ramp
#define AX_MIXER_CTRL_L         (1 << 0)
#define AX_MIXER_CTRL_R         (1 << 1)
#define AX_MIXER_CTRL_DELTA     (1 << 2)
#define AX_MIXER_CTRL_S         (1 << 3)
#define AX_MIXER_CTRL_DELTA_S   (1 << 4)
#define AX_MIXER_CTRL_A_L       (1 << 16)
#define AX_MIXER_CTRL_A_R       (1 << 17)
#define AX_MIXER_CTRL_A_DELTA   (1 << 18)
#define AX_MIXER_CTRL_A_S       (1 << 19)
#define AX_MIXER_CTRL_A_DELTA_S (1 << 20)
#define AX_MIXER_CTRL_B_L       (1 << 21)
#define AX_MIXER_CTRL_B_R       (1 << 22)
#define AX_MIXER_CTRL_B_DELTA   (1 << 23)
#define AX_MIXER_CTRL_B_S       (1 << 24)
#define AX_MIXER_CTRL_B_DELTA_S (1 << 25)
#define AX_MIXER_CTRL_C_L       (1 << 26)
#define AX_MIXER_CTRL_C_R       (1 << 27)
#define AX_MIXER_CTRL_C_DELTA   (1 << 28)
#define AX_MIXER_CTRL_C_S       (1 << 29)
#define AX_MIXER_CTRL_C_DELTA_S (1 << 30)

#define AX_PRIORITY_STACKS 32
#define AX_PRIORITY_MAX (AX_PRIORITY_STACKS - 1)

// AX
void AXInit(void);
void AXInitSpecifyMem(u32 nVoices, void* pMemory);
void AXQuit(void);
BOOL AXIsInit(void);

// AXAlloc
void AXFreeVoice(AXVPB* p);
AXVPB* AXAcquireVoice(u32 priority, void (*callback)(void *), u32 userContext);
void AXSetVoicePriority(AXVPB* p, u32 priority);

// AXAux
void AXRegisterAuxACallback(AXAuxCallback callback, void* context);
void AXRegisterAuxBCallback(AXAuxCallback callback, void* context);
void AXRegisterAuxCCallback(AXAuxCallback callback, void* context);

// AXCL
void AXSetMode(u32 mode);
u32 AXGetMode(void);
void AXSetCompressor(u32 i);

// AXOut
extern AXPROFILE __AXLocalProfile;

void AXSetStepMode(u32 i);
AXCallback AXRegisterCallback(AXCallback callback);
s32 AXRmtGetSamples(s32 chan, s16* p, s32 samples);
s32 AXRmtAdvancePtr(s32 samples);

// AXProf
void AXInitProfile(AXPROFILE* profile, u32 maxProfiles);
u32 AXGetProfile(void);

// AXVPB
void AXSetVoiceSrcType(AXVPB* p, u32 type);
void AXSetVoiceState(AXVPB* p, u16 state);
void AXSetVoiceType(AXVPB* p, u16 type);
void AXSetVoiceMix(AXVPB* p, AXPBMIX* mix);
void AXSetVoiceVe(AXVPB* p, AXPBVE* ve);
void AXSetVoiceAddr(AXVPB* p, AXPBADDR* addr);
void AXSetVoiceLoop(AXVPB* p, u16 loop);
void AXSetVoiceLoopAddr(AXVPB* p, u32 addr);
void AXSetVoiceEndAddr(AXVPB* p, u32 addr);
void AXSetVoiceAdpcm(AXVPB* p, AXPBADPCM* adpcm);
void AXSetVoiceSrc(AXVPB* p, AXPBSRC* src_);
void AXSetVoiceSrcRatio(AXVPB* p, f32 ratio);
void AXSetVoiceAdpcmLoop(AXVPB* p, AXPBADPCMLOOP* adpcmloop);
void AXSetVoiceRmtOn(AXVPB* p, u16 on);
void AXSetVoiceRmtMix(AXVPB* p, AXPBRMTMIX* mix);

void AXGetAuxACallback(AXAuxCallback* cbOut, void** contextOut);
u16 AXGetAuxAReturnVolume(void);
u16 AXGetAuxBReturnVolume(void);
u16 AXGetAuxCReturnVolume(void);
void AXSetAuxAReturnVolume(u16 volume);
void AXSetAuxBReturnVolume(u16 volume);
void AXSetAuxCReturnVolume(u16 volume);

#ifdef __cplusplus
}
#endif

#endif // _REVOLUTION_AX_H_

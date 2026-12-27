#include <revolution/ax.h>
#include <revolution/mem.h>
#include <revolution/os.h>

#include "__ax.h"

/* DSP cycles for one output of the mixer, by its five flags */
static u32 __AXMixCycles[32] = {
    2, 408, 408, 810, 1404, 1404, 1404, 1404,
    408, 816, 816, 1218, 1812, 1812, 1812, 1812,
    707, 1115, 1115, 1517, 2111, 2111, 2111, 2111,
    707, 1115, 1115, 1517, 2111, 2111, 2111, 2111,
};

/* the same for one Wii Remote speaker channel, by its two flags */
static u32 __AXRmtMixCycles[4] = {
    4, 86, 151, 151,
};

static AXPB __AXPBBuffer[AX_MAX_VOICES] ATTRIBUTE_ALIGN(32);
static AXPBITDBUFFER __AXITDBuffer[AX_MAX_VOICES] ATTRIBUTE_ALIGN(32);
static AXVPB __AXVPBBuffer[AX_MAX_VOICES] ATTRIBUTE_ALIGN(32);

static u32 __AXMaxDspCycles;
static u32 __AXRecDspCycles;
static u32 __AXNumVoices;
static u32 __AXMaxVoices;
static AXVPB* __AXVPB;
static AXPBITDBUFFER* __AXITD;
static AXPB* __AXPB;

u32 __AXGetNumVoices(void) {
    return __AXNumVoices;
}

static void __AXServiceVPB(AXVPB* pvpb) {
    AXPB* ppbDsp;
    AXPB* ppbUser;
    u32 sync;

    __AXNumVoices += 1;
    ppbDsp = &__AXPB[pvpb->index];
    ppbUser = &pvpb->pb;
    sync = pvpb->sync;

    if (sync == 0) {
        ppbUser->state = ppbDsp->state;
        ppbUser->ve.currentVolume = ppbDsp->ve.currentVolume;
        ppbUser->addr.currentAddressHi = ppbDsp->addr.currentAddressHi;
        ppbUser->addr.currentAddressLo = ppbDsp->addr.currentAddressLo;
        return;
    }

    if (sync & AX_SYNC_FLAG_COPYALL) {
        memcpy(ppbDsp, ppbUser, sizeof(AXPB));
        return;
    }

    if (sync & AX_SYNC_FLAG_COPYSELECT) {
        ppbDsp->srcSelect = ppbUser->srcSelect;
        ppbDsp->coefSelect = ppbUser->coefSelect;
    }

    if (sync & AX_SYNC_FLAG_COPYMXRCTRL) {
        ppbDsp->mixerCtrl = ppbUser->mixerCtrl;
    }

    if (sync & AX_SYNC_FLAG_COPYSTATE) {
        ppbDsp->state = ppbUser->state;
    } else {
        ppbUser->state = ppbDsp->state;
    }

    if (sync & AX_SYNC_FLAG_COPYTYPE) {
        ppbDsp->type = ppbUser->type;
    }

    if (sync & AX_SYNC_FLAG_COPYAXPBMIX) {
        memcpy(&ppbDsp->mix, &ppbUser->mix, sizeof(ppbDsp->mix));
    }

    if (sync & AX_SYNC_FLAG_COPYTSHIFT) {
        ppbDsp->itd.targetShiftL = ppbUser->itd.targetShiftL;
        ppbDsp->itd.targetShiftR = ppbUser->itd.targetShiftR;
    } else if (sync & AX_SYNC_FLAG_COPYITD) {
        u16* src = (void*)&ppbUser->itd;
        u16* dst = (void*)&ppbDsp->itd;
        u32* itd;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;

        itd = pvpb->itdBuffer;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
        *itd++ = 0;
    }

    if (sync & AX_SYNC_FLAG_COPYDPOP) {
        memcpy(&ppbDsp->dpop, &ppbUser->dpop, sizeof(ppbDsp->dpop));
    }

    if (sync & AX_SYNC_FLAG_COPYSWAPVOL) {
        ppbUser->ve.currentVolume = ppbDsp->ve.currentVolume;
        ppbDsp->ve.currentDelta = ppbUser->ve.currentDelta;
    } else if (sync & AX_SYNC_FLAG_COPYVOL) {
        ppbDsp->ve.currentVolume = ppbUser->ve.currentVolume;
        ppbDsp->ve.currentDelta = ppbUser->ve.currentDelta;
    }

    if (sync & (AX_SYNC_FLAG_COPYLOOP | AX_SYNC_FLAG_COPYLOOPADDR | AX_SYNC_FLAG_COPYENDADDR | AX_SYNC_FLAG_COPYCURADDR)) {
        if (sync & AX_SYNC_FLAG_COPYLOOP) {
            ppbDsp->addr.loopFlag = ppbUser->addr.loopFlag;
        }
        if (sync & AX_SYNC_FLAG_COPYLOOPADDR) {
            *(u32*)&ppbDsp->addr.loopAddressHi = *(u32*)&ppbUser->addr.loopAddressHi;
        }
        if (sync & AX_SYNC_FLAG_COPYENDADDR) {
            *(u32*)&ppbDsp->addr.endAddressHi = *(u32*)&ppbUser->addr.endAddressHi;
        }
        if (sync & AX_SYNC_FLAG_COPYCURADDR) {
            *(u32*)&ppbDsp->addr.currentAddressHi = *(u32*)&ppbUser->addr.currentAddressHi;
        } else {
            *(u32*)&ppbUser->addr.currentAddressHi = *(u32*)&ppbDsp->addr.currentAddressHi;
        }
    } else if (sync & AX_SYNC_FLAG_COPYADDR) {
        u32* src = (void*)&ppbUser->addr;
        u32* dst = (void*)&ppbDsp->addr;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    } else {
        ppbUser->addr.currentAddressHi = ppbDsp->addr.currentAddressHi;
        ppbUser->addr.currentAddressLo = ppbDsp->addr.currentAddressLo;
    }

    if (sync & AX_SYNC_FLAG_COPYADPCM) {
        u32* src = (void*)&ppbUser->adpcm;
        u32* dst = (void*)&ppbDsp->adpcm;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }

    if (sync & AX_SYNC_FLAG_COPYRATIO) {
        ppbDsp->src.ratioHi = ppbUser->src.ratioHi;
        ppbDsp->src.ratioLo = ppbUser->src.ratioLo;
    } else if (sync & AX_SYNC_FLAG_COPYSRC) {
        u16* src = (void*)&ppbUser->src;
        u16* dst = (void*)&ppbDsp->src;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }

    if (sync & AX_SYNC_FLAG_COPYADPCMLOOP) {
        u16* src = (void*)&ppbUser->adpcmLoop;
        u16* dst = (void*)&ppbDsp->adpcmLoop;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }

    if (sync & AX_SYNC_FLAG_COPYLPFCOEFS) {
        ppbDsp->lpf.a0 = ppbUser->lpf.a0;
        ppbDsp->lpf.b0 = ppbUser->lpf.b0;
    } else if (sync & AX_SYNC_FLAG_COPYLPF) {
        u16* src = (void*)&ppbUser->lpf;
        u16* dst = (void*)&ppbDsp->lpf;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }

    if (sync & AX_SYNC_FLAG_COPYBIQUADCOEFS) {
        ppbDsp->biquad.b0 = ppbUser->biquad.b0;
        ppbDsp->biquad.b1 = ppbUser->biquad.b1;
        ppbDsp->biquad.b2 = ppbUser->biquad.b2;
        ppbDsp->biquad.a1 = ppbUser->biquad.a1;
        ppbDsp->biquad.a2 = ppbUser->biquad.a2;
    } else if (sync & AX_SYNC_FLAG_COPYBIQUAD) {
        u16* src = (void*)&ppbUser->biquad;
        u16* dst = (void*)&ppbDsp->biquad;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }

    if (sync & AX_SYNC_FLAG_COPYRMTON) {
        ppbDsp->rmtOn = ppbUser->rmtOn;
    }

    if (sync & AX_SYNC_FLAG_COPYRMTMXRCTRL) {
        ppbDsp->rmtMixerCtrl = ppbUser->rmtMixerCtrl;
    }

    if (sync & AX_SYNC_FLAG_COPYRMTMIX) {
        memcpy(&ppbDsp->rmtMix, &ppbUser->rmtMix, sizeof(ppbDsp->rmtMix));
    }

    if (sync & AX_SYNC_FLAG_COPYRMTDPOP) {
        memcpy(&ppbDsp->rmtDpop, &ppbUser->rmtDpop, sizeof(ppbDsp->rmtDpop));
    }

    if (sync & AX_SYNC_FLAG_COPYRMTSRC) {
        memcpy(&ppbDsp->rmtSrc, &ppbUser->rmtSrc, sizeof(ppbDsp->rmtSrc));
    }

    if (sync & AX_SYNC_FLAG_COPYRMTIIRLPFCOEFS) {
        ppbDsp->rmtIIR.lpf.a0 = ppbUser->rmtIIR.lpf.a0;
        ppbDsp->rmtIIR.lpf.b0 = ppbUser->rmtIIR.lpf.b0;
    } else if (sync & AX_SYNC_FLAG_COPYRMTIIRBIQUADCOEFS) {
        ppbDsp->rmtIIR.biquad.b0 = ppbUser->rmtIIR.biquad.b0;
        ppbDsp->rmtIIR.biquad.b1 = ppbUser->rmtIIR.biquad.b1;
        ppbDsp->rmtIIR.biquad.b2 = ppbUser->rmtIIR.biquad.b2;
        ppbDsp->rmtIIR.biquad.a1 = ppbUser->rmtIIR.biquad.a1;
        ppbDsp->rmtIIR.biquad.a2 = ppbUser->rmtIIR.biquad.a2;
    } else if (sync & AX_SYNC_FLAG_COPYRMTIIR) {
        u16* src = (void*)&ppbUser->rmtIIR;
        u16* dst = (void*)&ppbDsp->rmtIIR;

        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
        *dst++ = *src++;
    }
}

static void __AXDumpVPB(AXVPB* pvpb) {
    AXPB* ppbDsp;

    ppbDsp = &__AXPB[pvpb->index];
    if (ppbDsp->state == AX_VOICE_RUN) {
        __AXDepopVoice(ppbDsp);
    }

    ppbDsp->state = pvpb->pb.state = AX_VOICE_STOP;
    __AXPushCallbackStack(pvpb);
}

static u32 __AXGetSrcCycles(u32 srcSelect, u32 ratio) {
    if (srcSelect == 0) {
        return ((ratio * 512 + 0x8000) >> 16) + 0x619;
    }

    if (srcSelect == 1) {
        return ((ratio * 512 + 0x8000) >> 16) + 0x5BA;
    }

    return 0x25D;
}

static u32 __AXGetMixerCycles(u32 mixerCtrl) {
    return __AXMixCycles[mixerCtrl & 0x1F] + __AXMixCycles[(mixerCtrl >> 16) & 0x1F] +
           __AXMixCycles[(mixerCtrl >> 21) & 0x1F] + __AXMixCycles[(mixerCtrl >> 26) & 0x1F];
}

static u32 __AXGetRmtMixerCycles(u32 mixerCtrl) {
    return __AXRmtMixCycles[mixerCtrl & 3] + __AXRmtMixCycles[(mixerCtrl >> 2) & 3] +
           __AXRmtMixCycles[(mixerCtrl >> 4) & 3] + __AXRmtMixCycles[(mixerCtrl >> 6) & 3] +
           __AXRmtMixCycles[(mixerCtrl >> 8) & 3] + __AXRmtMixCycles[(mixerCtrl >> 10) & 3] +
           __AXRmtMixCycles[(mixerCtrl >> 12) & 3] + __AXRmtMixCycles[(mixerCtrl >> 14) & 3];
}

void __AXSyncPBs(u32 lessDspCycles) {
    u32 cycles;
    u32 i;
    AXVPB* pvpb;

    __AXNumVoices = 0;
    DCInvalidateRange(__AXPB, __AXMaxVoices * sizeof(AXPB));
    DCInvalidateRange(__AXITD, __AXMaxVoices * sizeof(AXPBITDBUFFER));
    cycles = __AXGetCommandListCycles() + 0x20 + __AXMaxVoices * 600 + lessDspCycles;

    for (i = AX_PRIORITY_MAX; i; i--) {
        for (pvpb = __AXGetStackHead(i); pvpb; pvpb = pvpb->next) {
            if (pvpb->pb.itd.flag == 1) {
                cycles += 0x81;
            }

            if (pvpb->depop != 0) {
                __AXDepopVoice(&__AXPB[pvpb->index]);
            }

            if (pvpb->pb.state == AX_VOICE_RUN) {
                cycles += 0x183;

                if (pvpb->pb.lpf.on) {
                    cycles += 0x135;
                }

                if (pvpb->pb.biquad.on) {
                    cycles += 0x400;
                }

                if (pvpb->pb.itd.flag == 1) {
                    cycles += 0x1B;
                }

                cycles += __AXGetSrcCycles(pvpb->pb.srcSelect, (pvpb->pb.src.ratioHi << 16) | pvpb->pb.src.ratioLo);
                cycles += __AXGetMixerCycles(pvpb->pb.mixerCtrl);

                if (pvpb->pb.rmtOn == 1) {
                    cycles += 0x265;

                    if (pvpb->pb.rmtIIR.lpf.on == 1) {
                        cycles += 0x76;
                    } else if (pvpb->pb.rmtIIR.lpf.on == 2) {
                        cycles += 0x342;
                    }

                    cycles += __AXGetRmtMixerCycles(pvpb->pb.rmtMixerCtrl);
                }

                if (__AXMaxDspCycles > cycles) {
                    __AXServiceVPB(pvpb);
                } else {
                    __AXDumpVPB(pvpb);
                }
            } else {
                __AXServiceVPB(pvpb);
            }

            pvpb->sync = 0;
            pvpb->depop = 0;
        }
    }

    __AXRecDspCycles = cycles;

    for (pvpb = __AXGetStackHead(0); pvpb; pvpb = pvpb->next) {
        if (pvpb->depop != 0) {
            __AXDepopVoice(&__AXPB[pvpb->index]);
        }

        pvpb->depop = 0;
        __AXPB[pvpb->index].state = AX_VOICE_STOP;
    }

    DCFlushRange(__AXPB, __AXMaxVoices * sizeof(AXPB));
    DCFlushRange(__AXITD, __AXMaxVoices * sizeof(AXPBITDBUFFER));
}

AXPB* __AXGetPBs(void) {
    return __AXPB;
}

void __AXSetPBDefault(AXVPB* p) {
    p->pb.state = AX_VOICE_STOP;
    p->pb.itd.flag = 0;
    p->sync = AX_SYNC_FLAG_COPYSTATE | AX_SYNC_FLAG_COPYITD | AX_SYNC_FLAG_COPYLPF |
              AX_SYNC_FLAG_COPYBIQUAD | AX_SYNC_FLAG_COPYRMTON | AX_SYNC_FLAG_COPYRMTSRC |
              AX_SYNC_FLAG_COPYRMTIIR;
    p->pb.lpf.on = 0;
    p->pb.biquad.on = 0;
    p->pb.rmtOn = 0;
    p->pb.rmtIIR.lpf.on = 0;
    p->pb.rmtSrc.currentAddressFrac = 0;
    p->pb.rmtSrc.last_samples[0] = 0;
    p->pb.rmtSrc.last_samples[1] = 0;
    p->pb.rmtSrc.last_samples[2] = 0;
    p->pb.rmtSrc.last_samples[3] = 0;
}

static void __AXVPBInitCommon(void);

void __AXVPBInit(void) {
    __AXMaxVoices = AX_MAX_VOICES;
    __AXPB = __AXPBBuffer;
    __AXITD = __AXITDBuffer;
    __AXVPB = __AXVPBBuffer;

    __AXVPBInitCommon();
}

void __AXVPBInitSpecifyMem(u32 nVoices, void* pMemory) {
    u8* p;

    if (nVoices > AX_MAX_VOICES || pMemory == NULL || ((u32)pMemory & 0x1F)) {
        return;
    }

    p = pMemory;
    __AXMaxVoices = nVoices;
    __AXPB = (AXPB*)p;
    p += nVoices * sizeof(AXPB);
    __AXITD = (AXPBITDBUFFER*)p;
    p += nVoices * sizeof(AXPBITDBUFFER);
    __AXVPB = (AXVPB*)p;

    __AXVPBInitCommon();
}

static void __AXVPBInitCommon(void) {
    u32 i;
    AXPB* ppb;
    AXPBITDBUFFER* ppbi;
    AXVPB* pvpb;
    u32* p;

    __AXMaxDspCycles = OS_BUS_CLOCK / 667;
    __AXRecDspCycles = 0;

    p = (u32*)__AXPB;
    for (i = __AXMaxVoices * (sizeof(AXPB) / 4); i != 0; i--) {
        *p = 0;
        p++;
    }

    p = (u32*)__AXITD;
    for (i = __AXMaxVoices * (sizeof(AXPBITDBUFFER) / 4); i != 0; i--) {
        *p = 0;
        p++;
    }

    p = (u32*)__AXVPB;
    for (i = __AXMaxVoices * (sizeof(AXVPB) / 4); i != 0; i--) {
        *p = 0;
        p++;
    }

    for (i = 0; i < __AXMaxVoices; i++) {
        ppb = &__AXPB[i];
        ppbi = &__AXITD[i];
        pvpb = &__AXVPB[i];

        pvpb->index = i;
        pvpb->itdBuffer = ppbi;
        __AXSetPBDefault(pvpb);

        if (i == __AXMaxVoices - 1) {
            pvpb->pb.nextHi = pvpb->pb.nextLo = ppb->nextHi = ppb->nextLo = 0;
        } else {
            pvpb->pb.nextHi = (u16)((u32)(ppb + 1) >> 16);
            pvpb->pb.nextLo = (u16)(u32)(ppb + 1);
            ppb->nextHi = (u16)((u32)(ppb + 1) >> 16);
            ppb->nextLo = (u16)(u32)(ppb + 1);
        }

        pvpb->pb.currHi = (u16)((u32)ppb >> 16);
        pvpb->pb.currLo = (u16)(u32)ppb;
        ppb->currHi = (u16)((u32)ppb >> 16);
        ppb->currLo = (u16)(u32)ppb;
        pvpb->pb.itd.bufferHi = (u16)((u32)ppbi >> 16);
        pvpb->pb.itd.bufferLo = (u16)(u32)ppbi;
        ppb->itd.bufferHi = (u16)((u32)ppbi >> 16);
        ppb->itd.bufferLo = (u16)(u32)ppbi;

        pvpb->priority = 1;
        __AXPushFreeStack(pvpb);
    }

    DCFlushRange(__AXPB, __AXMaxVoices * sizeof(AXPB));
}

void __AXVPBQuit(void) {
    __AXPB = NULL;
    __AXITD = NULL;
    __AXVPB = NULL;
    __AXMaxVoices = 0;
}

void AXSetVoiceSrcType(AXVPB* p, u32 type) {
    BOOL old;
    AXPB* ppb;


    old = OSDisableInterrupts();
    ppb = &p->pb;
    switch(type) {
    case AX_SRC_TYPE_NONE:
        ppb->srcSelect = 2;
        break;
    case AX_SRC_TYPE_LINEAR:
        ppb->srcSelect = 1;
        break;
    case AX_SRC_TYPE_4TAP_8K:
        ppb->srcSelect = 0;
        ppb->coefSelect = 0;
        break;
    case AX_SRC_TYPE_4TAP_12K:
        ppb->srcSelect = 0;
        ppb->coefSelect = 1;
        break;
    case AX_SRC_TYPE_4TAP_16K:
        ppb->srcSelect = 0;
        ppb->coefSelect = 2;
        break;
    }

    p->sync |= AX_SYNC_FLAG_COPYSELECT;
    OSRestoreInterrupts(old);
}

void AXSetVoiceState(AXVPB* p, u16 state) {
    BOOL old;

    old = OSDisableInterrupts();
    if (p->pb.state == state) {
        OSRestoreInterrupts(old);
    } else {
        p->pb.state = state;
        p->sync |= AX_SYNC_FLAG_COPYSTATE;
        if (state == AX_VOICE_STOP) {
            p->depop = 1;
        }
        OSRestoreInterrupts(old);
    }
}

void AXSetVoiceType(AXVPB* p, u16 type) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.type = type;
    p->sync |= AX_SYNC_FLAG_COPYTYPE;
    OSRestoreInterrupts(old);
}

void AXSetVoiceMix(AXVPB* p, AXPBMIX* mix) {
    BOOL old;
    u32 mixerCtrl;
    u16* dst;
    u16* src;

    src = (u16*)mix;
    dst = (u16*)&p->pb.mix;
    mixerCtrl = 0;

    old = OSDisableInterrupts();

    if ((*dst++ = *src++)) mixerCtrl |= 0x1;
    if ((*dst++ = *src++)) mixerCtrl |= 0x5;
    if ((*dst++ = *src++)) mixerCtrl |= 0x2;
    if ((*dst++ = *src++)) mixerCtrl |= 0x6;
    if ((*dst++ = *src++)) mixerCtrl |= 0x10000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x50000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x20000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x60000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x200000;
    if ((*dst++ = *src++)) mixerCtrl |= 0xA00000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x400000;
    if ((*dst++ = *src++)) mixerCtrl |= 0xC00000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x4000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x14000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x8000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x18000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x8;
    if ((*dst++ = *src++)) mixerCtrl |= 0x18;
    if ((*dst++ = *src++)) mixerCtrl |= 0x80000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x180000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x1000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x3000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x20000000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x60000000;

    p->pb.mixerCtrl = mixerCtrl;
    p->sync |= AX_SYNC_FLAG_COPYAXPBMIX | AX_SYNC_FLAG_COPYMXRCTRL;
    OSRestoreInterrupts(old);
}

void AXSetVoiceVe(AXVPB* p, AXPBVE* ve) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.ve.currentVolume = ve->currentVolume;
    p->pb.ve.currentDelta = ve->currentDelta;
    p->sync |= AX_SYNC_FLAG_COPYVOL;
    OSRestoreInterrupts(old);
}

void AXSetVoiceAddr(AXVPB* p, AXPBADDR* addr) {
    BOOL old;
    u32* dst;
    u32* src;

    dst = (void*)&p->pb.addr;
    src = (void*)addr;

    old = OSDisableInterrupts();
    {
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src);
    }

    switch(addr->format) {
    case 0:
        break;
    case 10:
        dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0x08000000; dst+=1;
        *(dst) = 0; dst+=1;
        break;
    case 25:
        dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0; dst+=1;
        *(dst) = 0x01000000; dst+=1;
        *(dst) = 0; dst+=1;
        break;
    }

    p->sync &= ~(AX_SYNC_FLAG_COPYLOOP | AX_SYNC_FLAG_COPYLOOPADDR | AX_SYNC_FLAG_COPYENDADDR | AX_SYNC_FLAG_COPYCURADDR);
    p->sync |= (AX_SYNC_FLAG_COPYADDR | AX_SYNC_FLAG_COPYADPCM);
    OSRestoreInterrupts(old);
}

void AXSetVoiceLoop(AXVPB* p, u16 loop) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.addr.loopFlag = loop;
    p->sync |= AX_SYNC_FLAG_COPYLOOP;
    OSRestoreInterrupts(old);
}

void AXSetVoiceLoopAddr(AXVPB* p, u32 addr) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.addr.loopAddressHi = (addr >> 0x10);
    p->pb.addr.loopAddressLo = (addr);
    p->sync |= AX_SYNC_FLAG_COPYLOOPADDR;
    OSRestoreInterrupts(old);
}

void AXSetVoiceEndAddr(AXVPB* p, u32 addr) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.addr.endAddressHi = (addr >> 0x10);
    p->pb.addr.endAddressLo = (addr);
    p->sync |= AX_SYNC_FLAG_COPYENDADDR;
    OSRestoreInterrupts(old);
}

void AXSetVoiceAdpcm(AXVPB* p, AXPBADPCM* adpcm) {
    BOOL old;
    u32* dst;
    u32* src;

    dst = (void*)&p->pb.adpcm;
    src = (void*)adpcm;

    old = OSDisableInterrupts();

    {
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
    }
    p->sync |= AX_SYNC_FLAG_COPYADPCM;
    OSRestoreInterrupts(old);
}

void AXSetVoiceSrc(AXVPB* p, AXPBSRC* src_) {
    BOOL old;
    u16* dst;
    u16* src;

    dst = (void*)&p->pb.src;
    src = (void*)src_;

    old = OSDisableInterrupts();
    {
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
    }
    p->sync &= ~(AX_SYNC_FLAG_COPYRATIO);
    p->sync |= AX_SYNC_FLAG_COPYSRC;
    OSRestoreInterrupts(old);
}

void AXSetVoiceSrcRatio(AXVPB* p, f32 ratio) {
    u32 r;
    BOOL old;

    old = OSDisableInterrupts();
    r = 65536.0f * ratio;
    p->pb.src.ratioHi = ((u32)r >> 0x10);
    p->pb.src.ratioLo = ((u32)r);
    p->sync |= AX_SYNC_FLAG_COPYRATIO;
    OSRestoreInterrupts(old);
}

void AXSetVoiceAdpcmLoop(AXVPB* p, AXPBADPCMLOOP* adpcmloop) {
    BOOL old;
    u16* dst;
    u16* src;

    dst = (void*)&p->pb.adpcmLoop;
    src = (void*)adpcmloop;
    old = OSDisableInterrupts();
    {
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
        *(dst) = *(src); dst+=1; src+=1;
    }
    p->sync |= AX_SYNC_FLAG_COPYADPCMLOOP;
    OSRestoreInterrupts(old);
}

void AXSetVoiceRmtOn(AXVPB* p, u16 on) {
    BOOL old;

    old = OSDisableInterrupts();
    p->pb.rmtOn = on;
    p->sync |= AX_SYNC_FLAG_COPYRMTON;
    OSRestoreInterrupts(old);
}

void AXSetVoiceRmtMix(AXVPB* p, AXPBRMTMIX* mix) {
    BOOL old;
    u16 mixerCtrl;
    u16* dst;
    u16* src;

    src = (u16*)mix;
    dst = (u16*)&p->pb.rmtMix;
    mixerCtrl = 0;

    old = OSDisableInterrupts();

    if ((*dst++ = *src++)) mixerCtrl |= 0x1;
    if ((*dst++ = *src++)) mixerCtrl |= 0x2;
    if ((*dst++ = *src++)) mixerCtrl |= 0x4;
    if ((*dst++ = *src++)) mixerCtrl |= 0x8;
    if ((*dst++ = *src++)) mixerCtrl |= 0x10;
    if ((*dst++ = *src++)) mixerCtrl |= 0x20;
    if ((*dst++ = *src++)) mixerCtrl |= 0x40;
    if ((*dst++ = *src++)) mixerCtrl |= 0x80;
    if ((*dst++ = *src++)) mixerCtrl |= 0x100;
    if ((*dst++ = *src++)) mixerCtrl |= 0x200;
    if ((*dst++ = *src++)) mixerCtrl |= 0x400;
    if ((*dst++ = *src++)) mixerCtrl |= 0x800;
    if ((*dst++ = *src++)) mixerCtrl |= 0x1000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x2000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x4000;
    if ((*dst++ = *src++)) mixerCtrl |= 0x8000;

    p->pb.rmtMixerCtrl = mixerCtrl;
    p->sync |= AX_SYNC_FLAG_COPYRMTMXRCTRL | AX_SYNC_FLAG_COPYRMTMIX;
    OSRestoreInterrupts(old);
}

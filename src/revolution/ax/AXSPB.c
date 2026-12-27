#include <revolution/ax.h>
#include <revolution/os.h>

#include "__ax.h"

static AXSPB __AXStudio ATTRIBUTE_ALIGN(32);

static s32 __AXSpbAL;
static s32 __AXSpbAR;
static s32 __AXSpbAS;
static s32 __AXSpbAAL;
static s32 __AXSpbAAR;
static s32 __AXSpbAAS;
static s32 __AXSpbABL;
static s32 __AXSpbABR;
static s32 __AXSpbABS;
static s32 __AXSpbACL;
static s32 __AXSpbACR;
static s32 __AXSpbACS;
static s32 __AXSpbMain0;
static s32 __AXSpbMain1;
static s32 __AXSpbMain2;
static s32 __AXSpbMain3;
static s32 __AXSpbAux0;
static s32 __AXSpbAux1;
static s32 __AXSpbAux2;
static s32 __AXSpbAux3;

u32 __AXGetStudio(void) {
    return (u32)&__AXStudio;
}

#pragma push
#pragma dont_inline on
void __AXDepopFade(s32* hostSum, s32* dspVolume, s16* dspDelta) {
    int frames;
    s32 delta;

    frames = *hostSum / AX_IN_SAMPLES_PER_FRAME;

    if (frames) {
        delta = *hostSum / AX_IN_SAMPLES_PER_FRAME;
        if (delta > 20) {
            delta = 20;
        }
        if (delta < -20) {
            delta = -20;
        }
        *dspVolume = *hostSum;
        *hostSum -= delta * AX_IN_SAMPLES_PER_FRAME;
        *dspDelta = delta * -1;
        return;
    }

    *hostSum = 0;
    *dspVolume = 0;
    *dspDelta = 0;
}

void __AXDepopFadeRmt(s32* hostSum, s32* dspVolume, s16* dspDelta) {
    int frames;
    s32 delta;

    frames = *hostSum / AX_SAMPLES_PER_FRAME_RMT;

    if (frames) {
        delta = *hostSum / AX_SAMPLES_PER_FRAME_RMT;
        if (delta > 20) {
            delta = 20;
        }
        if (delta < -20) {
            delta = -20;
        }
        *dspVolume = *hostSum;
        *hostSum -= delta * AX_SAMPLES_PER_FRAME_RMT;
        *dspDelta = delta * -1;
        return;
    }

    *hostSum = 0;
    *dspVolume = 0;
    *dspDelta = 0;
}
#pragma pop

void __AXPrintStudio(void) {
    __AXDepopFade(&__AXSpbAL, (void*)&__AXStudio.dpopLHi, &__AXStudio.dpopLDelta);
    __AXDepopFade(&__AXSpbAR, (void*)&__AXStudio.dpopRHi, &__AXStudio.dpopRDelta);
    __AXDepopFade(&__AXSpbAS, (void*)&__AXStudio.dpopSHi, &__AXStudio.dpopSDelta);
    __AXDepopFade(&__AXSpbAAL, (void*)&__AXStudio.dpopALHi, &__AXStudio.dpopALDelta);
    __AXDepopFade(&__AXSpbAAR, (void*)&__AXStudio.dpopARHi, &__AXStudio.dpopARDelta);
    __AXDepopFade(&__AXSpbAAS, (void*)&__AXStudio.dpopASHi, &__AXStudio.dpopASDelta);
    __AXDepopFade(&__AXSpbABL, (void*)&__AXStudio.dpopBLHi, &__AXStudio.dpopBLDelta);
    __AXDepopFade(&__AXSpbABR, (void*)&__AXStudio.dpopBRHi, &__AXStudio.dpopBRDelta);
    __AXDepopFade(&__AXSpbABS, (void*)&__AXStudio.dpopBSHi, &__AXStudio.dpopBSDelta);
    __AXDepopFade(&__AXSpbACL, (void*)&__AXStudio.dpopCLHi, &__AXStudio.dpopCLDelta);
    __AXDepopFade(&__AXSpbACR, (void*)&__AXStudio.dpopCRHi, &__AXStudio.dpopCRDelta);
    __AXDepopFade(&__AXSpbACS, (void*)&__AXStudio.dpopCSHi, &__AXStudio.dpopCSDelta);
    __AXDepopFadeRmt(&__AXSpbMain0, (void*)&__AXStudio.dpopMain0Hi, &__AXStudio.dpopMain0Delta);
    __AXDepopFadeRmt(&__AXSpbMain1, (void*)&__AXStudio.dpopMain1Hi, &__AXStudio.dpopMain1Delta);
    __AXDepopFadeRmt(&__AXSpbMain2, (void*)&__AXStudio.dpopMain2Hi, &__AXStudio.dpopMain2Delta);
    __AXDepopFadeRmt(&__AXSpbMain3, (void*)&__AXStudio.dpopMain3Hi, &__AXStudio.dpopMain3Delta);
    __AXDepopFadeRmt(&__AXSpbAux0, (void*)&__AXStudio.dpopAux0Hi, &__AXStudio.dpopAux0Delta);
    __AXDepopFadeRmt(&__AXSpbAux1, (void*)&__AXStudio.dpopAux1Hi, &__AXStudio.dpopAux1Delta);
    __AXDepopFadeRmt(&__AXSpbAux2, (void*)&__AXStudio.dpopAux2Hi, &__AXStudio.dpopAux2Delta);
    __AXDepopFadeRmt(&__AXSpbAux3, (void*)&__AXStudio.dpopAux3Hi, &__AXStudio.dpopAux3Delta);
    DCFlushRange(&__AXStudio, sizeof(__AXStudio));
}

void __AXSPBInit(void) {
    __AXSpbAL =
    __AXSpbAR =
    __AXSpbAS =
    __AXSpbAAL =
    __AXSpbAAR =
    __AXSpbAAS =
    __AXSpbABL =
    __AXSpbABR =
    __AXSpbABS =
    __AXSpbACL =
    __AXSpbACR =
    __AXSpbACS =
    __AXSpbMain0 =
    __AXSpbMain1 =
    __AXSpbMain2 =
    __AXSpbMain3 =
    __AXSpbAux0 =
    __AXSpbAux1 =
    __AXSpbAux2 =
    __AXSpbAux3 = 0;
}

void __AXSPBQuit(void) {}

void __AXDepopVoice(AXPB* p) {
    __AXSpbAL += p->dpop.aL;
    __AXSpbAAL += p->dpop.aAuxAL;
    __AXSpbABL += p->dpop.aAuxBL;
    __AXSpbACL += p->dpop.aAuxCL;
    __AXSpbAR += p->dpop.aR;
    __AXSpbAAR += p->dpop.aAuxAR;
    __AXSpbABR += p->dpop.aAuxBR;
    __AXSpbACR += p->dpop.aAuxCR;
    __AXSpbAS += p->dpop.aS;
    __AXSpbAAS += p->dpop.aAuxAS;
    __AXSpbABS += p->dpop.aAuxBS;
    __AXSpbACS += p->dpop.aAuxCS;
    __AXSpbMain0 += p->rmtDpop.aMain0;
    __AXSpbMain1 += p->rmtDpop.aMain1;
    __AXSpbMain2 += p->rmtDpop.aMain2;
    __AXSpbMain3 += p->rmtDpop.aMain3;
    __AXSpbAux0 += p->rmtDpop.aAux0;
    __AXSpbAux1 += p->rmtDpop.aAux1;
    __AXSpbAux2 += p->rmtDpop.aAux2;
    __AXSpbAux3 += p->rmtDpop.aAux3;
}

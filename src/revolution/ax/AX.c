#include <revolution/ax.h>
#include <revolution/os.h>

#include "__ax.h"

#ifdef SDK_AUG2010
#define BUILD_DATE "Aug 23 2010"
#define BUILD_TIME "17:29:51"
#endif

#ifdef SDK_AUG2010
#if DEBUG
const char* __AXVersion = "<< RVL_SDK - AX \tdebug build: "BUILD_DATE" "BUILD_TIME" (0x4302_145) >>";
#else
const char* __AXVersion = "<< RVL_SDK - AX \trelease build: "BUILD_DATE" "BUILD_TIME" (0x4302_145) >>";
#endif
#endif

static BOOL __init = FALSE;

void AXInit(void) {
    if (!__init) {
        OSRegisterVersion(__AXVersion);

        __AXAllocInit();
        __AXVPBInit();
        __AXSPBInit();
        __AXAuxInit();
        __AXClInit();
        __AXOutInit(0);

        __init = TRUE;
    }
}

void AXInitSpecifyMem(u32 nVoices, void* pMemory) {
    if (!__init) {
        OSRegisterVersion(__AXVersion);

        __AXAllocInit();
        __AXVPBInitSpecifyMem(nVoices, pMemory);
        __AXSPBInit();
        __AXAuxInit();
        __AXClInit();
        __AXOutInit(0);

        __init = TRUE;
    }
}

void AXQuit(void) {
    if (__init) {
        __AXOutQuit();
        __AXAllocQuit();
        __AXVPBQuit();
        __AXSPBQuit();
        __AXAuxQuit();
        __AXClQuit();

        __init = FALSE;
    }
}

BOOL AXIsInit(void) {
    return __init;
}

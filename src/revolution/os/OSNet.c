#include <revolution/os.h>
#include <revolution/sc.h>
#include <revolution/ipc.h>

#include "__os.h"

static OSShutdownFunctionInfo ShutdownFuncInfo;

static IOSFd nwc24ShtFd = -1;
static int nwc24ShtRetryRest = 0;
static BOOL NWC24iIsRequestPending = FALSE;

BOOL NWC24Shutdown_(BOOL, u32);

static IOSError CallbackAsyncIpc(IOSError, void*);

static inline NWC24Err NWC24iOpenResourceManager_(const char* callerName, const char* path, IOSFd* fd, u32 flags) {
    if (!fd) {
        return -3;
    }

    *fd = IOS_Open(path, flags);
    if (*fd < IOS_ERROR_OK) {
        if (*fd == IOS_ERROR_NOEXISTS) {
            return -29;
        } else {
            return -42;
        }
    }

    return NWC24_OK;
}

static inline NWC24Err NWC24iCloseResourceManager_(const char* callerName, IOSFd fd) {
    int rt = IOS_Close(fd);
    if (rt < IOS_ERROR_OK) {
        return -42;
    }

    return NWC24_OK;
}

static inline NWC24Err NWC24iIoctlResourceManager_(const char* callerName, IOSFd fd, s32 cmd, void* input, u32 inputLen, void* output, u32 outputLen) {
    int rt = IOS_Ioctl(fd, cmd, input, inputLen, output, outputLen);
    if (rt < IOS_ERROR_OK) {
        return -42;
    }

    return NWC24_OK;
}

static inline NWC24Err NWC24iIoctlResourceManagerAsync_(const char* callerName, IOSFd fd, s32 cmd, void* input, u32 inputLen, void* output, u32 outputLen, void* cbArg) {
    int rt = IOS_IoctlAsync(fd, cmd, input, inputLen, output, outputLen, CallbackAsyncIpc, cbArg);
    if (rt < IOS_ERROR_OK) {
        return -42;
    }

    NWC24iIsRequestPending = TRUE;
    return NWC24_OK;
}

static inline BOOL NWC24iIsAsyncRequestPending_(void) {
    return NWC24iIsRequestPending;
}

static inline s32 CheckCallingStatus(const char* callerName) {
    if (OSGetCurrentThread() == 0) {
        return -1;
    }

    return 0;
}

static inline void REXInit(void) {}

static inline NWC24Err GetRTC(int* rtc) {
    OSTime time;
    u32 bias;
    u32 status;
    do {
        status = SCCheckStatus();
        if (status == 2) {
            return -1;
        }
    } while (status != 0);

    bias = SCGetCounterBias();
    time = OSGetTime();
    *rtc = (time / OS_TIMER_CLOCK) - bias;
    return NWC24_OK;
}

// The original build kept these functions separate.
#pragma auto_inline off

void __OSInitNet(void) {
    NWC24Err cur_err;
    s32 res;
    OSIOSRev iosRev;

    REXInit();
    __OSGetIOSRev(&iosRev);

    if (iosRev.major <= 4 || iosRev.major == 9) {
        return;
    }

    cur_err = NWC24iPrepareShutdown();

    if (cur_err != NWC24_OK) {
        if (cur_err < NWC24_OK) {
            OSReport("Failed to register network shutdown function. %d\n", cur_err);
        }

        res = NWC24SuspendScheduler();
        if (res < NWC24_OK) {
            OSReport("Failed to suspend the WiiConnect24 scheduler. %d\n", res);
        }
    }

    if (!__OSInIPL) {
        cur_err = NWC24iSynchronizeRtcCounter(0);
        
        if (cur_err != NWC24_OK) {
            OSReport("Failed to synchronize time with network resource managers. %d\n", cur_err);
        }
    }
}

NWC24Err NWC24iPrepareShutdown(void) {
    static char name[] = "NWC24iPrepareShutdown";
    NWC24Err rt = NWC24_OK;
    ShutdownFuncInfo.func = NWC24Shutdown_;
    ShutdownFuncInfo.priority = 110;
    OSRegisterShutdownFunction(&ShutdownFuncInfo);

    if (nwc24ShtFd < 0) {
        rt = NWC24iOpenResourceManager_(name, "/dev/net/kd/request", &nwc24ShtFd, 1);
    }

    nwc24ShtRetryRest = 5;

    if (rt == NWC24_OK) {
        rt = 1;
    }

    return rt;
}

NWC24Err NWC24iSynchronizeRtcCounter(BOOL param_0) {
    NWC24Err rt;
    int rtc;

    rt = GetRTC(&rtc);
    if (rt != NWC24_OK) {
        return rt;
    }

    return NWC24iSetRtcCounter_(rtc, param_0 ? TRUE : FALSE);
}

NWC24Err NWC24SuspendScheduler(void) {
    static char name[] = "NWC24SuspendScheduler";
    static u8 susResult[0x20] ATTRIBUTE_ALIGN(32);
    NWC24Err rt = NWC24_OK;
    NWC24Err closeRt = NWC24_OK;
    IOSFd fd;

    rt = CheckCallingStatus(name);
    if (rt < NWC24_OK) {
        return rt;
    }

    rt = NWC24iOpenResourceManager_(name, "/dev/net/kd/request", &fd, 0);
    if (rt >= NWC24_OK) {
        rt = NWC24iIoctlResourceManager_(name, fd, 1, NULL, 0, &susResult, sizeof(susResult));
        if (rt >= NWC24_OK) {
            rt = *(NWC24Err*)susResult;
        }

        closeRt = NWC24iCloseResourceManager_(name, fd);
        if (closeRt < NWC24_OK) {
            rt = closeRt;
        }
    }

    return rt;
}

// The game does not call this function, so only its name is left in the DOL.
NWC24Err NWC24ResumeScheduler(void) {
    static char name[] = "NWC24ResumeScheduler";
    return CheckCallingStatus(name);
}

NWC24Err NWC24iRequestShutdown(u32 event, s32* result) {
    static char name[] = "NWC24iRequestShutdown";
    static u32 shtBuffer[8];
    static u32 shtResult[8];
    NWC24Err ret = NWC24_OK;

    shtBuffer[0] = event;
    ret = NWC24iIoctlResourceManagerAsync_(name, nwc24ShtFd, 0x28, shtBuffer, 0x20, shtResult, 0x20, result);
    return ret;
}

BOOL NWC24Shutdown_(BOOL final, u32 event) {
    static BOOL shuttingdown;
    static s32 result;

    if (final) {
        return TRUE;
    }

    if (shuttingdown) {
        if (NWC24iIsAsyncRequestPending_()) {
            return FALSE;
        }

        if (result >= 0) {
            return TRUE;
        }

        if (nwc24ShtRetryRest > 0) {
            shuttingdown = FALSE;
            nwc24ShtRetryRest--;
        } else {
            OSReport("NWC24Shutdown_: Give up!\n");
            return 1;
        }
    } else {
        if (NWC24iRequestShutdown(event, &result) >= NWC24_OK) {
            shuttingdown = TRUE;
        }
    }

    return FALSE;
}

NWC24Err NWC24iSetRtcCounter_(int rtc, BOOL param_1) {
    static char name[] = "NWC24iSetRtcCounter_";
    static u32 nwc24TimeCommonBuffer[8] ATTRIBUTE_ALIGN(32);
    static u32 nwc24TimeCommonResult[8] ATTRIBUTE_ALIGN(32);
    NWC24Err rt = NWC24_OK;
    NWC24Err closeRt = NWC24_OK;
    IOSFd fd;

    rt = CheckCallingStatus(name);
    if (rt < NWC24_OK) {
        return rt;
    }

    rt = NWC24iOpenResourceManager_(name, "/dev/net/kd/time", &fd, 0);
    if (rt >= NWC24_OK) {
        nwc24TimeCommonBuffer[0] = rtc;
        nwc24TimeCommonBuffer[1] = param_1;

        rt = NWC24iIoctlResourceManager_(name, fd, 0x17, &nwc24TimeCommonBuffer, sizeof(nwc24TimeCommonBuffer), &nwc24TimeCommonResult, sizeof(nwc24TimeCommonResult));
        if (rt >= NWC24_OK) {
            rt = *(int*)nwc24TimeCommonResult;
        }

        closeRt = NWC24iCloseResourceManager_(name, fd);
        if (rt >= NWC24_OK) {
            rt = closeRt;
        }
    }

    return rt;
}

static IOSError CallbackAsyncIpc(IOSError param_0, void* param_1) {
    if (param_1 != 0) {
        *(IOSError*)param_1 = param_0;
    }

    NWC24iIsRequestPending = FALSE;
    return 0;
}

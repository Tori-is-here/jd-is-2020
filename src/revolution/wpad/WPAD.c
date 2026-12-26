#include <revolution/wpad.h>

#include <revolution/dvd.h>
#include <revolution/sc.h>
#include <revolution/vi.h>
#include <revolution/wpad/bte.h>
#include <revolution/wud.h>
#include <cstdio>
#include <cstring>

#include "__wpad.h"
#include "__wud.h"

extern volatile BOOL __OSIsReturnToIdle;

static const char* __WPADVersion = "<< RVL_SDK - WPAD \trelease build: Aug 23 2010 19:49:06 (0x4302_145) >>";

static BOOL OnShutdown(BOOL final, u32 event);
static OSShutdownFunctionInfo ShutdownFunctionInfo = {OnShutdown, 127};

static u8 _wpadRegShutdown = 0;
static u16 _wpadSenseCnt = 0;
static u8 _wpadCheckCnt = 0;
static u16 _wpadAfhCnt = 0;
static u8 _wpadExtCnt[WPAD_MAX_CONTROLLERS] = {0, 0, 0, 0};
static u8 _wpadRumbleCnt[WPAD_MAX_CONTROLLERS] = {0, 0, 0, 0};
static BOOL _wpadStartup = FALSE;
static int _wpadOnReconnect = -1;
static int _wpadReconnectWait = 0;

static u16 _wpad_diff_count_threshold[WPAD_MAX_NZFILTERS] = {6, 4, 6, 12};
static u16 _wpad_hyst_count_threshold[WPAD_MAX_NZFILTERS] = {30, 30, 30, 30};

WPADInitFunc _wpadVSMInit = NULL;
WPADInitFunc _wpadTRNInit = NULL;
WPADInitFunc _wpadGTRInit = NULL;
WPADInitFunc _wpadDRMInit = NULL;
WPADInitFunc _wpadTKOInit = NULL;
WPADInitFunc _wpadTBLInit = NULL;
WPADInitFunc _wpadBLKInit = NULL;
WPADInitFunc _wpadDRWInit = NULL;

BOOL _enabledVSM = FALSE;
BOOL _enabledTRN = FALSE;
BOOL _enabledGTR = FALSE;
BOOL _enabledDRM = FALSE;
BOOL _enabledTKO = FALSE;
BOOL _enabledTBL = FALSE;
BOOL _enabledBLK = FALSE;
BOOL _enabledDRW = FALSE;

static OSAlarm _wpadManageAlarm;
WPADControlBlock* __rvl_p_wpadcb[WPAD_MAX_CONTROLLERS];
static u8 __wpadManageHandlerStack[4096];
static s8 _wpadHandle2PortTable[16];
static WPADControlBlock __rvl_wpadcb[WPAD_MAX_CONTROLLERS];

u8 _wpadGameType;
const char* _wpadGameCode;
u8 _wpadSleepTime;
u8 _wpadDpdSensitivity;
u8 _wpadSensorBarPos;
BOOL _wpadRumbleFlag;
u8 _wpadSpeakerVolume;
static u8 _wpadScSetting;
static vu8 _wpadShutdown;
static s8 _wpadAfhChannel;
static u8 _wpadIsUsedChannel[WPAD_MAX_CONTROLLERS];
static BOOL _wpadInitialized;
static BOOL _wpadUsedCallback;

typedef struct WPADLint {
    u32 w[18];
} WPADLint;

// modulus of the extension certification
static const WPADLint _wpadCertN = {{
    0x00000010, 0xa3dc5f11, 0x1b2ec797, 0xac9657b8, 0xcbeb788d, 0x991ef8b8,
    0x70caa54e, 0x071ce896, 0x63252cd0, 0xfd8b6316, 0x9e835020, 0xbf9ed1ef,
    0x0f870932, 0xbc88b819, 0xaf2c02e5, 0x657bbfb9, 0x81194f1c, 0x00000000,
}};

// certification multiplier for a challenge of 1
static const WPADLint _wpadCertV = {{
    0x00000010, 0x99d2071a, 0x8d823a01, 0x4c50a978, 0xd8a5bfff, 0x4caf5ce8,
    0x13a71cba, 0x6fcff21b, 0x8c5399bf, 0x8896982d, 0xcb6ec891, 0x6ba136da,
    0x25b8f224, 0x8f0f42c0, 0x15ea9941, 0xfdd1903e, 0x1af308b6, 0x00000000,
}};

static void __wpadClearControlBlock(s32 chan);
static void __wpadConnectionCallback(WUDDevInfo* info, u8 open);
static void __wpadReceiveCallback(u8 handle, u8* p_rpt, u16 len);
static void __wpadDisconnectCallback(s32 chan, s32 result);
static void __wpadCertFailed(s32 chan);
void __wpadCertWork(s32 chan);

#define IS_MPLS_DEV(type)                                                                          \
    (((type) >= WPAD_DEV_MOTION_PLUS && (type) <= WPAD_DEV_MPLS_PT_CLASSIC) || (type) == WPAD_DEV_MPLS_PT_FUTURE)

static void* __wpadNoAlloc(u32 size) {
    return NULL;
}

static BOOL __wpadNoFree(void* ptr) {
    return FALSE;
}

BOOL WPADIsEnabledVSM(void) {
    return _enabledVSM;
}

BOOL WPADIsEnabledTRN(void) {
    return _enabledTRN;
}

BOOL WPADIsEnabledGTR(void) {
    return _enabledGTR;
}

BOOL WPADIsEnabledDRM(void) {
    return _enabledDRM;
}

BOOL WPADIsEnabledTKO(void) {
    return _enabledTKO;
}

BOOL WPADIsEnabledTBL(void) {
    return _enabledTBL;
}

BOOL WPADIsEnabledBLK(void) {
    return _enabledBLK;
}

BOOL WPADIsEnabledDRW(void) {
    return _enabledDRW;
}

s32 WBCSetupCalibration(void) {
    return -1;
}

static inline void __wpadShutdownNow(void) {
    BOOL enable = OSDisableInterrupts();
    int i;

    if (_wpadShutdown) {
        OSRestoreInterrupts(enable);
        return;
    }

    _wpadShutdown = TRUE;
    WUDSetVisibility(0, 0);

    for (i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        WUDSetDeviceHistory(i, NULL);
    }

    OSCancelAlarm(&_wpadManageAlarm);
    WUDSetHidRecvCallback(NULL);
    WUDShutdown(FALSE);
    OSRestoreInterrupts(enable);
}

static void __wpadReconnect(BOOL reconnect) {
    BOOL enable = OSDisableInterrupts();

    if (!_wpadStartup) {
        OSRestoreInterrupts(enable);
        return;
    }

    if (_wpadShutdown) {
        OSRestoreInterrupts(enable);
        return;
    }

    _wpadShutdown = TRUE;
    _wpadOnReconnect = reconnect;
    OSRestoreInterrupts(enable);
}

static BOOL OnShutdown(BOOL final, u32 event) {
    s32 status = WUDGetStatus();
    BOOL now;

    if (final || status == WPAD_STATE_DISABLED) {
        return TRUE;
    }

    if (status == WPAD_STATE_DISABLING || status == WPAD_STATE_ENABLING || status == WPAD_STATE_ENABLED) {
        return FALSE;
    }

    if (WUDIsBusy()) {
        WUDCancelSyncDevice();
        return FALSE;
    }

    switch (event) {
    case 0:
        WUDRegisterAllocator(__wpadNoAlloc, __wpadNoFree);
    case 2:
    case 3:
        now = TRUE;
        break;
    case 1:
    case 4:
    case 6:
        now = FALSE;
        break;
    case 5:
        now = __OSIsReturnToIdle ? TRUE : FALSE;
        break;
    }

    if (now) {
        __wpadShutdownNow();
    } else {
        __wpadReconnect(TRUE);
    }

    return FALSE;
}

s32 WPADiGetStatus(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 status;

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    OSRestoreInterrupts(enable);
    return status;
}

static s32 __wpadSendDataSub(s32 chan, WPADCommand cmd) {
    BOOL enable;
    BOOL motor;
    s8 handle;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8 rep_id = (u8)cmd.command;
    u8* p_data = cmd.data;
    u16 len = cmd.len;
    BT_HDR* p_buf;
    u8* ptr;
    s32 status;

    enable = OSDisableInterrupts();
    handle = p_wpd->devHandle;
    status = p_wpd->status;

    if (handle < 0) {
        OSRestoreInterrupts(enable);
        return WPAD_ERR_INVALID;
    }

    p_wpd->status = WPAD_ERR_BUSY;
    motor = p_wpd->motorRunning & _wpadRumbleFlag;

    if (rep_id == WPAD_HIDREP_VIBRATOR) {
        p_wpd->status = status;
    } else if (rep_id == WPAD_HIDREP_STRM) {
        p_wpd->status = status;
        p_wpd->audioFrames--;
    } else {
        switch (rep_id) {
        case WPAD_HIDREP_WRDATA:
            break;

        case WPAD_HIDREP_RDDATA:
            p_wpd->wmReadErr = 0;
            p_wpd->wmReadAddr = cmd.readAddr;
            p_wpd->wmReadLength = cmd.readLen;
            p_wpd->wmReadDataPtr = cmd.readBuf;
            break;

        case WPAD_HIDREP_GETSTAT:
            p_wpd->status = status;
            p_wpd->infoOut = cmd.info;
            p_wpd->statusReqBusy = 1;
            break;

        default:
            p_data[0] |= 0x2;
            break;
        }

        p_wpd->cmdBlkCallback = cmd.callback;
        p_wpd->lastReportId = rep_id;
        p_wpd->lastReportSendTime = __OSGetSystemTime() + OSSecondsToTicks(2);
        p_wpd->cmdTimeoutAction = 0;
    }
    OSRestoreInterrupts(enable);

    p_buf = GKI_getbuf((u8)(10 + len + sizeof(BT_HDR)));
    p_buf->len = (u8)(len + 1);
    p_buf->offset = 10;
    ptr = (u8*)(p_buf + 1) + p_buf->offset;

    ptr[0] = rep_id;
    memcpy(ptr + 1, p_data, len);

    if (motor) {
        ptr[1] |= 1;
    } else {
        ptr[1] &= ~1;
    }

    BTA_HhSendData((u8)handle, p_buf);
    return WPAD_ERR_OK;
}

void WPADGetAddress(s32 chan, u8* addr) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s8 handle;
    u8* devAddr;

    enable = OSDisableInterrupts();
    handle = p_wpd->devHandle;
    OSRestoreInterrupts(enable);

    devAddr = _WUDGetDevAddr(handle);

    if (devAddr) {
        memcpy(addr, devAddr, 6);
    } else {
        memset(addr, 0, 6);
    }
}

void WPADiDisconnect(s32 chan, BOOL polite) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    u8 addr[6];

    if (WPADiGetStatus(chan) != WPAD_ERR_NO_CONTROLLER) {
        if (polite) {
            enable = OSDisableInterrupts();
            if (p_wpd->disconnect) {
                OSRestoreInterrupts(enable);
                return;
            }

            p_wpd->disconnect = 1;
            OSRestoreInterrupts(enable);
            WPADControlLed(chan, 0, __wpadDisconnectCallback);
        } else {
            WPADGetAddress(chan, addr);
            btm_remove_acl(addr);
        }
    }
}

static void __wpadCalcRadioQuality(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u32 packet = 2;
    u16 rs;

    if (_wpadSenseCnt != 10) {
        return;
    }

    rs = (u16)(p_wpd->radioSensitivity * (10 - 1));
    rs += (u16)((p_wpd->packetCnt * 100) / packet);
    rs /= 10;
    rs = (u16)((rs > 100) ? 100 : rs);

    p_wpd->radioSensitivity = (u8)rs;
    p_wpd->packetCnt = 0;

    if (p_wpd->radioQuality) {
        if (rs > 85) {
            p_wpd->radioQuality = 0;
            p_wpd->radioQualityOkMs = 0;
        } else if (rs > 80) {
            p_wpd->radioQualityOkMs++;
            if (p_wpd->radioQualityOkMs >= 20) {
                p_wpd->radioQuality = 0;
                p_wpd->radioQualityOkMs = 0;
            }
        }
    } else {
        if (rs < 75) {
            p_wpd->radioQuality = 1;
            p_wpd->radioQualityOkMs = 0;
        } else if (rs < 80) {
            p_wpd->radioQualityOkMs++;
            if (p_wpd->radioQualityOkMs >= 1) {
                p_wpd->radioQuality = 1;
                p_wpd->radioQualityOkMs = 0;
            }
        }
    }
}

static u32 __wpadFmt2Size(u32 fmt) {
    u32 fmtSize;

    switch (fmt) {
    case WPAD_FMT_FS_BTN:
    case WPAD_FMT_FS_BTN_ACC:
    case WPAD_FMT_FS_BTN_ACC_DPD:
        fmtSize = sizeof(WPADFSStatus);
        break;
    case WPAD_FMT_CLASSIC_BTN:
    case WPAD_FMT_CLASSIC_BTN_ACC:
    case WPAD_FMT_CLASSIC_BTN_ACC_DPD:
    case WPAD_FMT_GUITAR:
    case WPAD_FMT_DRUM:
    case WPAD_FMT_TAIKO:
    case WPAD_FMT_TURNTABLE:
        fmtSize = sizeof(WPADCLStatus);
        break;
    case WPAD_FMT_BULK:
        fmtSize = sizeof(WPADBKStatus);
        break;
    case WPAD_FMT_TRAIN:
        fmtSize = sizeof(WPADTRStatus);
        break;
    case WPAD_FMT_UNK_20:
        fmtSize = sizeof(WPADDRWStatus);
        break;
    case WPAD_FMT_BALANCE_CHECKER:
        fmtSize = sizeof(WPADBLStatus);
        break;
    case WPAD_FMT_VSM:
        fmtSize = sizeof(WPADVSStatus);
        break;
    case WPAD_FMT_BTN_ACC_DPD_EXTENDED:
        fmtSize = sizeof(WPADStatusEx);
        break;
    case WPAD_FMT_MOTION_PLUS:
        fmtSize = sizeof(WPADMPStatus);
        break;
    default:
        fmtSize = sizeof(WPADStatus);
        break;
    }

    return fmtSize;
}

static u8 IsButtonChanged(u16 curr, u16 prev) {
    return (u8)((curr != prev) ? 1 : 0);
}

static u8 IsAnalogChanged(s32 curr, s32 prev, s32 threshold) {
    s32 diff = ((curr - prev) < 0) ? prev - curr : curr - prev;
    return (u8)((diff > threshold) ? 1 : 0);
}

static BOOL IsFilterPassed(WPADControlBlock* p_wpd, BOOL changed, u32 filter) {
    if (changed) {
        p_wpd->filterDiff[filter]++;
        if (p_wpd->filterDiff[filter] > _wpad_diff_count_threshold[filter]) {
            p_wpd->filterDiff[filter] = 0;
            p_wpd->filterSame[filter] = 0;
            return TRUE;
        }
    } else {
        p_wpd->filterSame[filter] = (u16)((p_wpd->filterSame[filter] + 1) % _wpad_hyst_count_threshold[filter]);
        if (p_wpd->filterSame[filter] == _wpad_hyst_count_threshold[filter] - 1) {
            if (p_wpd->filterDiff[filter] > 0) {
                p_wpd->filterDiff[filter]--;
            }
        }
    }
    return FALSE;
}

static BOOL __wpadIsControllerDataChanged(WPADControlBlock* p_wpd, void* p_curr, void* p_prev) {
    WPADStatus* curr = (WPADStatus*)p_curr;
    WPADStatus* prev = (WPADStatus*)p_prev;
    u8 result = 0;
    BOOL changed;

    if ((curr->err == WPAD_ERR_OK || curr->err == WPAD_ERR_CORRUPTED) &&
        (prev->err == WPAD_ERR_OK || prev->err == WPAD_ERR_CORRUPTED)) {
        result |= IsButtonChanged(curr->button, prev->button);

        changed = IsAnalogChanged(curr->accX, prev->accX, 12) | IsAnalogChanged(curr->accY, prev->accY, 12) |
                  IsAnalogChanged(curr->accZ, prev->accZ, 12);
        result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_ACC);

        changed = IsAnalogChanged(curr->obj[0].x, prev->obj[0].x, 2) |
                  IsAnalogChanged(curr->obj[0].y, prev->obj[0].y, 2) |
                  IsAnalogChanged(curr->obj[1].x, prev->obj[1].x, 2) |
                  IsAnalogChanged(curr->obj[1].y, prev->obj[1].y, 2) |
                  IsAnalogChanged(curr->obj[2].x, prev->obj[2].x, 2) |
                  IsAnalogChanged(curr->obj[2].y, prev->obj[2].y, 2) |
                  IsAnalogChanged(curr->obj[3].x, prev->obj[3].x, 2) |
                  IsAnalogChanged(curr->obj[3].y, prev->obj[3].y, 2);
        result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_DPD);
    }

    if (curr->err == WPAD_ERR_OK && prev->err == WPAD_ERR_OK) {
        switch (p_wpd->dataFormat) {
        case WPAD_FMT_FS_BTN:
        case WPAD_FMT_FS_BTN_ACC:
        case WPAD_FMT_FS_BTN_ACC_DPD: {
            WPADFSStatus* fsCurr = (WPADFSStatus*)p_curr;
            WPADFSStatus* fsPrev = (WPADFSStatus*)p_prev;

            changed = IsAnalogChanged(fsCurr->fsAccX, fsPrev->fsAccX, 12) |
                      IsAnalogChanged(fsCurr->fsAccY, fsPrev->fsAccY, 12) |
                      IsAnalogChanged(fsCurr->fsAccZ, fsPrev->fsAccZ, 12);
            result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_EXT);
            result |= IsAnalogChanged(fsCurr->fsStickX, fsPrev->fsStickX, 1);
            result |= IsAnalogChanged(fsCurr->fsStickY, fsPrev->fsStickY, 1);
            break;
        }

        case WPAD_FMT_CLASSIC_BTN:
        case WPAD_FMT_CLASSIC_BTN_ACC:
        case WPAD_FMT_CLASSIC_BTN_ACC_DPD:
        case WPAD_FMT_GUITAR:
        case WPAD_FMT_DRUM:
        case WPAD_FMT_TAIKO:
        case WPAD_FMT_TURNTABLE: {
            WPADCLStatus* clCurr = (WPADCLStatus*)p_curr;
            WPADCLStatus* clPrev = (WPADCLStatus*)p_prev;
            s32 lstk;
            s32 rstk;
            s32 trig;

            switch (p_wpd->devMode) {
            case 1:
                lstk = 16;
                rstk = 32;
                trig = 8;
                break;
            case 3:
                lstk = 4;
                rstk = 4;
                trig = 1;
                break;
            default:
                lstk = 1;
                rstk = 1;
                trig = 1;
                break;
            }

            result |= IsButtonChanged(clCurr->clButton, clPrev->clButton);
            result |= IsAnalogChanged(clCurr->clLStickX / lstk, clPrev->clLStickX / lstk, 1);
            result |= IsAnalogChanged(clCurr->clLStickY / lstk, clPrev->clLStickY / lstk, 1);
            result |= IsAnalogChanged(clCurr->clRStickX / rstk, clPrev->clRStickX / rstk, 1);
            result |= IsAnalogChanged(clCurr->clRStickY / rstk, clPrev->clRStickY / rstk, 1);
            result |= IsAnalogChanged(clCurr->clTriggerL / trig, clPrev->clTriggerL / trig, 1);
            result |= IsAnalogChanged(clCurr->clTriggerR / trig, clPrev->clTriggerR / trig, 1);
            break;
        }

        case WPAD_FMT_TRAIN: {
            WPADTRStatus* trCurr = (WPADTRStatus*)p_curr;
            WPADTRStatus* trPrev = (WPADTRStatus*)p_prev;

            result |= IsButtonChanged(trCurr->trButton, trPrev->trButton);
            result |= IsAnalogChanged(trCurr->brake, trPrev->brake, 1);
            result |= IsAnalogChanged(trCurr->mascon, trPrev->mascon, 1);
            break;
        }

        case WPAD_FMT_UNK_20: {
            WPADDRWStatus* drCurr = (WPADDRWStatus*)p_curr;
            WPADDRWStatus* drPrev = (WPADDRWStatus*)p_prev;

            result |= IsAnalogChanged(drCurr->x, drPrev->x, 1);
            result |= IsAnalogChanged(drCurr->y, drPrev->y, 1);
            result |= IsAnalogChanged(drCurr->pressure, drPrev->pressure, 2);
            break;
        }

        case WPAD_FMT_BALANCE_CHECKER: {
            WPADBLStatus* blCurr = (WPADBLStatus*)p_curr;
            WPADBLStatus* blPrev = (WPADBLStatus*)p_prev;

            changed = IsAnalogChanged(blCurr->press[0], blPrev->press[0], 50) |
                      IsAnalogChanged(blCurr->press[1], blPrev->press[1], 50) |
                      IsAnalogChanged(blCurr->press[2], blPrev->press[2], 50) |
                      IsAnalogChanged(blCurr->press[3], blPrev->press[3], 50);
            result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_EXT);
            break;
        }

        case WPAD_FMT_VSM: {
            WPADVSStatus* vsCurr = (WPADVSStatus*)p_curr;

            if (p_wpd->currPwmDuty) {
                result |= (vsCurr->at_0x42 > 200) ? 1 : 0;
            }
            break;
        }

        case WPAD_FMT_MOTION_PLUS: {
            WPADMPStatus* mpCurr = (WPADMPStatus*)p_curr;
            WPADMPStatus* mpPrev = (WPADMPStatus*)p_prev;

            changed = IsAnalogChanged(mpCurr->pitch, mpPrev->pitch, 64) |
                      IsAnalogChanged(mpCurr->yaw, mpPrev->yaw, 64) |
                      IsAnalogChanged(mpCurr->roll, mpPrev->roll, 64);
            result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_MPLS);

            if ((mpCurr->stat & 1) && (mpPrev->stat & 1)) {
                if (p_wpd->devMode == 5) {
                    changed = IsAnalogChanged(mpCurr->ext.fs.fsAccX, mpPrev->ext.fs.fsAccX, 12) |
                              IsAnalogChanged(mpCurr->ext.fs.fsAccY, mpPrev->ext.fs.fsAccY, 12) |
                              IsAnalogChanged(mpCurr->ext.fs.fsAccZ, mpPrev->ext.fs.fsAccZ, 12);
                    result |= IsFilterPassed(p_wpd, changed, WPAD_NZFILTER_EXT);
                    result |= IsAnalogChanged(mpCurr->ext.fs.fsStickX, mpPrev->ext.fs.fsStickX, 1);
                    result |= IsAnalogChanged(mpCurr->ext.fs.fsStickY, mpPrev->ext.fs.fsStickY, 1);
                } else if (p_wpd->devMode == 7) {
                    result |= IsButtonChanged(mpCurr->ext.cl.clButton, mpPrev->ext.cl.clButton);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clLStickX / 16, mpPrev->ext.cl.clLStickX / 16, 1);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clLStickY / 16, mpPrev->ext.cl.clLStickY / 16, 1);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clRStickX / 32, mpPrev->ext.cl.clRStickX / 32, 1);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clRStickY / 32, mpPrev->ext.cl.clRStickY / 32, 1);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clTriggerL / 8, mpPrev->ext.cl.clTriggerL / 8, 1);
                    result |= IsAnalogChanged(mpCurr->ext.cl.clTriggerR / 8, mpPrev->ext.cl.clTriggerR / 8, 1);
                }
            }
            break;
        }
        }
    }

    return result;
}

static void WPADRecalibrate(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();

    p_wpd->calibrated = 0;
    p_wpd->recalibrateCount = 0;
    OSRestoreInterrupts(enable);
}

static void __wpadCalcRecalibration(s32 chan, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    s8 cnt = 0;
    u16 clButton = 0;

    if (status->err != WPAD_ERR_OK && status->err != WPAD_ERR_CORRUPTED) {
        return;
    }

    if (status->button == (WPAD_BUTTON_A | WPAD_BUTTON_B | WPAD_BUTTON_MINUS | WPAD_BUTTON_PLUS)) {
        if (p_wpd->dataFormat == WPAD_FMT_FS_BTN ||
            p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC ||
            p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC_DPD ||
            p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN ||
            p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
            p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD ||
            p_wpd->dataFormat == WPAD_FMT_MOTION_PLUS) {
            cnt = 1;
        }
    }

    if (p_wpd->devType == WPAD_DEV_CLASSIC) {
        clButton = ((WPADCLStatus*)status)->clButton;
    }

    if (p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC) {
        clButton = ((WPADMPStatus*)status)->ext.cl.clButton;
    }

    if (clButton == 0x1450) {
        if (p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN ||
            p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
            p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD ||
            p_wpd->dataFormat == WPAD_FMT_MOTION_PLUS) {
            cnt = 1;
        }
    }

    p_wpd->recalibrateCount += cnt;

    if (p_wpd->recalibrateCount > 600) {
        WPADRecalibrate(chan);
    }
}

static void __SetScreenSaverFlag(BOOL flag) {
    if (flag) {
        VIResetRFIdle();
    }
}

static void __wpadCalcControllerData(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL screen = FALSE;
    BOOL enable;
    BOOL diff;
    WPADStatus* p_data;

    if (_wpadCheckCnt != 5) {
        return;
    }

    enable = OSDisableInterrupts();
    p_data = (WPADStatus*)&p_wpd->rxBufs[(u8)(p_wpd->rxBufIndex == 0)];
    OSRestoreInterrupts(enable);

    diff = __wpadIsControllerDataChanged(p_wpd, p_data, p_wpd->prBuf);
    __wpadCalcRecalibration(chan, p_data);

    if (diff) {
        screen = TRUE;
        p_wpd->lastUpdateTime = __OSGetSystemTime();
        memcpy(p_wpd->prBuf, p_data, WPAD_RX_DATASIZE);
    } else if (_wpadSleepTime > 0) {
        int sec = (int)OSTicksToSeconds(__OSGetSystemTime() - p_wpd->lastUpdateTime);

        if (sec > _wpadSleepTime * 60) {
            WPADiDisconnect(chan, FALSE);
        }
    }

    if (p_wpd->prBuf[0].base.err != WPAD_ERR_OK && p_wpd->prBuf[0].base.err != WPAD_ERR_CORRUPTED) {
        memcpy(p_wpd->prBuf, p_data, WPAD_RX_DATASIZE);
    }

    __SetScreenSaverFlag(screen);
}

static s8 __wpadGetQueueSize(WPADCmdQueue* queue) {
    BOOL enable;
    s8 num;

    enable = OSDisableInterrupts();

    num = (s8)(queue->tail - queue->head);
    if (num < 0) {
        num += queue->cmdlen;
    }

    OSRestoreInterrupts(enable);
    return num;
}

static BOOL __wpadGetCommand(WPADCmdQueue* queue, WPADCommand* cmd) {
    BOOL enable;

    if (__wpadGetQueueSize(queue) == 0) {
        return FALSE;
    }

    enable = OSDisableInterrupts();
    memcpy(cmd, queue->cmd + queue->head, sizeof(WPADCommand));
    OSRestoreInterrupts(enable);
    return TRUE;
}

static BOOL __wpadPopCommand(WPADCmdQueue* queue) {
    BOOL enable = OSDisableInterrupts();

    if (__wpadGetQueueSize(queue) == 0) {
        OSRestoreInterrupts(enable);
        return FALSE;
    }

    memset(queue->cmd + queue->head, 0, sizeof(WPADCommand));
    queue->head = (s8)((queue->head == queue->cmdlen - 1) ? 0 : queue->head + 1);

    OSRestoreInterrupts(enable);
    return TRUE;
}

static BOOL __wpadPushCommand(WPADCmdQueue* queue, WPADCommand cmd) {
    BOOL enable;

    enable = OSDisableInterrupts();

    if (__wpadGetQueueSize(queue) == queue->cmdlen - 1) {
        OSRestoreInterrupts(enable);
        return FALSE;
    }

    memset(queue->cmd + queue->tail, 0, sizeof(WPADCommand));
    memcpy(queue->cmd + queue->tail, &cmd, sizeof(WPADCommand));
    queue->tail = (s8)((queue->tail == queue->cmdlen - 1) ? 0 : queue->tail + 1);
    OSRestoreInterrupts(enable);
    return TRUE;
}

static s32 __wpadSendData(s32 chan, WPADCommand cmd) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 status;

    enable = OSDisableInterrupts();
    if (p_wpd->statusReqBusy) {
        status = WPAD_ERR_BUSY;
    } else {
        status = WPADiGetStatus(chan);
    }
    OSRestoreInterrupts(enable);

    if (status == WPAD_ERR_OK) {
        status = __wpadSendDataSub(chan, cmd);
    } else if (status == WPAD_ERR_BUSY) {
        if (OSTicksToSeconds(__OSGetSystemTime() - p_wpd->lastReportSendTime) > 1) {
            p_wpd->lastReportSendTime = __OSGetSystemTime();
            WPADiDisconnect(chan, FALSE);
        }
    }

    return status;
}

static BOOL __wpadProcessExtCommand(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADCommand cmd;
    BOOL result = FALSE;

    if (_wpadExtCnt[chan] == 5) {
        if (__wpadGetCommand(&p_wpd->extCmdQueue, &cmd)) {
            if (cmd.command == WPAD_HIDREP_REPTYPE || p_wpd->info.attach) {
                if (__wpadSendData(chan, cmd) == WPAD_ERR_OK) {
                    __wpadPopCommand(&p_wpd->extCmdQueue);
                    result = TRUE;
                    _wpadExtCnt[chan] = 0;
                }
            }
        }
    }

    _wpadExtCnt[chan] = (u8)((_wpadExtCnt[chan] == 5) ? _wpadExtCnt[chan] : _wpadExtCnt[chan] + 1);
    return result;
}

static BOOL __wpadProcessCommand(s32 chan, BOOL sent) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADCommand cmd;

    if (sent) {
        return TRUE;
    }

    if (__wpadGetCommand(&p_wpd->stdCmdQueue, &cmd)) {
        if (__wpadSendData(chan, cmd) == WPAD_ERR_OK) {
            __wpadPopCommand(&p_wpd->stdCmdQueue);
            return TRUE;
        }
    }

    return FALSE;
}

static void __wpadRumbleMotor(s32 chan, BOOL sendCmd) {
    WPADCommand cmd;

    if (sendCmd == TRUE || __wpadGetQueueSize(&_wpdcb[chan]->stdCmdQueue) > 0) {
        _wpdcb[chan]->motorBusy = FALSE;
    } else if (_wpadRumbleCnt[chan] == 5) {
        _wpdcb[chan]->motorBusy = FALSE;

        cmd.command = WPAD_HIDREP_VIBRATOR;
        cmd.len = 1;
        cmd.data[0] = 0;
        cmd.callback = NULL;

        __wpadSendDataSub(chan, cmd);
    }

    _wpadRumbleCnt[chan] = (u8)(_wpdcb[chan]->motorBusy ? _wpadRumbleCnt[chan] + 1 : 0);
}

static BOOL __wpadProcessReconnect(void) {
    int reconnect = _wpadOnReconnect;

    if (reconnect >= 0) {
        if (--_wpadReconnectWait <= 0) {
            BTA_DmSendHciReset();
            OSCancelAlarm(&_wpadManageAlarm);
            WUDSetHidRecvCallback(NULL);
            WUDShutdown(reconnect);
        }
        return TRUE;
    }

    return FALSE;
}

static void __wpadUpdateAfh(void) {
    BOOL enable;
    u8* channel;

    if (_wpadAfhCnt == 60000) {
        channel = (u8*)OSPhysicalToCached(0x31A2);
        DCInvalidateRange(channel, 1);

        if (_wpadAfhChannel != *channel) {
            enable = OSDisableInterrupts();
            _wpadAfhChannel = (s8)*channel;
            OSRestoreInterrupts(enable);
            WUDSetDisableChannel(_wpadAfhChannel);
        }
    }
}

static void __SetSensorBarPower(BOOL flag) {
    u32 reg;
    u32 regBak;
    BOOL enable;

    enable = OSDisableInterrupts();

    regBak = ACRReadReg(0xC0);

    if (flag) {
        reg = regBak | 0x100;
    } else {
        reg = regBak & ~0x100;
    }

    ACRWriteReg(0xC0, reg);
    OSRestoreInterrupts(enable);
}

static u8 __GetDpdSensitivity(void) {
    u8 level;

    level = (u8)SCGetBtDpdSensibility();
    if (level < 1) {
        level = 1;
    }
    if (level > 5) {
        level = 5;
    }

    return level;
}

static u8 __GetSensorBarPosition(void) {
    u8 pos;

    if (1 == SCGetWpadSensorBarPosition()) {
        pos = WPAD_SENSOR_BAR_POS_TOP;
    } else {
        pos = WPAD_SENSOR_BAR_POS_BOTTOM;
    }
    return pos;
}

static BOOL __GetMotorMode(void) {
    BOOL rumble;

    if (1 == SCGetWpadMotorMode()) {
        rumble = TRUE;
    } else {
        rumble = FALSE;
    }
    return rumble;
}

static u8 __ClampSpeakerVolume(u8 vol) {
    u8 v = vol;

    if (vol <= 0) {
        v = 0;
    }
    if (vol >= 127) {
        v = 127;
    }

    return v;
}

static u8 __GetSpeakerVolume(void) {
    u8 vol = SCGetWpadSpeakerVolume();

    return __ClampSpeakerVolume(vol);
}

static void __wpadGetScSettings(void) {
    if (SCCheckStatus() == 0) {
        WUDUpdateSCSetting();

        if (_wpadScSetting) {
            _wpadDpdSensitivity = __GetDpdSensitivity();
            _wpadSensorBarPos = __GetSensorBarPosition();
            _wpadRumbleFlag = __GetMotorMode();
            _wpadSpeakerVolume = __GetSpeakerVolume();
            _wpadScSetting = 0;
        }
    }
}

static void __wpadManageHandler(OSAlarm* alarm, OSContext* context) {
    s32 status;
    BOOL sendCmd;
    WPADChannel chan;

    status = WUDGetStatus();

    if (status != WPAD_STATE_SETUP) {
        if (status == WPAD_STATE_ENABLED && !_wpadInitialized) {
            _wpadInitialized = TRUE;
            _wpadReconnectWait = 50;
            WUDSetHidConnCallback(__wpadConnectionCallback);
            WUDSetHidRecvCallback(__wpadReceiveCallback);
        }
        return;
    }

    if (__wpadProcessReconnect()) {
        return;
    }

    __wpadUpdateAfh();
    __wpadGetScSettings();

    for (chan = 0; chan < WPAD_MAX_CONTROLLERS; chan++) {
        if (_wpdcb[chan]->used) {
            sendCmd = __wpadProcessExtCommand(chan);
            sendCmd |= __wpadProcessCommand(chan, sendCmd);
            __wpadRumbleMotor(chan, sendCmd);
            __wpadCalcControllerData(chan);
            __wpadCalcRadioQuality(chan);
        }

        if (_wpdcb[chan]->extWasDisconnected) {
            if (_wpdcb[chan]->reconnectExtMs-- < 0) {
                _wpdcb[chan]->extWasDisconnected = 0;
            }
        }

        __wpadCertWork(chan);

        if (_wpdcb[chan]->devType == WPAD_DEV_MOTION_PLUS || _wpdcb[chan]->devType == WPAD_DEV_MPLS_PT_FS ||
            _wpdcb[chan]->devType == WPAD_DEV_MPLS_PT_CLASSIC || _wpdcb[chan]->devType == WPAD_DEV_MPLS_PT_FUTURE) {
            if (_wpdcb[chan]->mplsUptimeMs < 200) {
                _wpdcb[chan]->mplsUptimeMs++;
            }
        }
    }

    _wpadSenseCnt = (u16)((_wpadSenseCnt == 10) ? 0 : _wpadSenseCnt + 1);
    _wpadCheckCnt = (u8)((_wpadCheckCnt == 5) ? 0 : _wpadCheckCnt + 1);
    _wpadAfhCnt = (u16)((_wpadAfhCnt == 60000) ? 0 : _wpadAfhCnt + 1);

    BTA_HhGetAclQueueInfo();
}

static void __wpadManageHandler0(OSAlarm* alarm, OSContext* context) {
    OSSwitchFiberEx((u32)alarm, (u32)context, 0, 0, (u32)__wpadManageHandler,
                    (u32)(__wpadManageHandlerStack + sizeof(__wpadManageHandlerStack)));
}

static void __wpadClearControlBlock(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->infoOut = NULL;
    p_wpd->motorRunning = FALSE;
    p_wpd->cmdBlkCallback = NULL;
    p_wpd->extensionCallback = NULL;
    p_wpd->samplingCallback = NULL;
    p_wpd->samplingBufs_ptr = NULL;
    p_wpd->samplingBufIndex = 0;
    p_wpd->samplingBufLength = 0;
    p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
    p_wpd->status = WPAD_ERR_NO_CONTROLLER;
    p_wpd->devType = WPAD_DEV_NONE;
    p_wpd->devMode = 0;
    p_wpd->calibrated = 0;
    p_wpd->recalibrateCount = 0;
    p_wpd->statusReqBusy = 0;
    p_wpd->dpdDummyObjSize = 12;
    p_wpd->currentDpdCommand = 0;
    p_wpd->pendingDpdCommand = 0;

    p_wpd->filterDiff[WPAD_NZFILTER_ACC] = 0;
    p_wpd->filterSame[WPAD_NZFILTER_ACC] = 0;
    p_wpd->filterDiff[WPAD_NZFILTER_DPD] = 0;
    p_wpd->filterSame[WPAD_NZFILTER_DPD] = 0;
    p_wpd->filterDiff[WPAD_NZFILTER_EXT] = 0;
    p_wpd->filterSame[WPAD_NZFILTER_EXT] = 0;
    p_wpd->filterDiff[WPAD_NZFILTER_MPLS] = 0;
    p_wpd->filterSame[WPAD_NZFILTER_MPLS] = 0;

    p_wpd->lastUpdateTime = __OSGetSystemTime();
    p_wpd->lastReportSendTime = __OSGetSystemTime();
    p_wpd->cmdTimeoutAction = 0;
    p_wpd->at_0x90d = 0;
    p_wpd->at_0x908 = 0;

    p_wpd->wmReadDataPtr = NULL;
    p_wpd->wmReadAddr = 0;
    p_wpd->wmReadLength = 0;
    p_wpd->wmReadErr = 0;

    p_wpd->devHandle = -1;
    p_wpd->used = FALSE;
    p_wpd->handshakeFinished = FALSE;
    p_wpd->oldFw = FALSE;
    p_wpd->radioQuality = 1;
    p_wpd->radioQualityOkMs = 0;
    p_wpd->audioFrames = 0;

    p_wpd->keyIdx = 0;
    p_wpd->radioSensitivity = 0;
    p_wpd->packetCnt = 0;
    p_wpd->disconnect = 1;

    p_wpd->getInfoBusy = 0;
    p_wpd->getInfoCB = NULL;
    p_wpd->savePower = 0;
    p_wpd->blcBattery = WPAD_BATTERY_LEVEL_MAX;
    p_wpd->savedDevType = WPAD_DEV_NONE;
    p_wpd->extWasDisconnected = 0;
    p_wpd->reconnectExtMs = 0;
    p_wpd->interleaveFlags = 0;

    memset(&p_wpd->info, 0, sizeof(WPADInfo));
    memset(p_wpd->wmReadDataBuf, 0, sizeof(p_wpd->wmReadDataBuf));
    memset(&p_wpd->devConf, 0, sizeof(WPADDevConfig));
    memset(&p_wpd->extConf, 0, sizeof(WPADExtConfig));
    memset(p_wpd->key, 0, sizeof(p_wpd->key));
    memset(p_wpd->ft, 0, sizeof(p_wpd->ft));
    memset(p_wpd->sb, 0, sizeof(p_wpd->sb));
    memset(&p_wpd->gameInfo, 0, sizeof(WPADMEMGameInfo));

    p_wpd->rxBufIndex = 0;
    memset(p_wpd->rxBufs, 0, WPAD_RX_DATASIZE * 2);
    p_wpd->rxBufs[0].base.err = WPAD_ERR_NO_CONTROLLER;
    p_wpd->rxBufs[1].base.err = WPAD_ERR_NO_CONTROLLER;
    memcpy(p_wpd->prBuf, p_wpd->rxBufs, WPAD_RX_DATASIZE);

    p_wpd->gameInfoErr[0] = WPAD_ERR_NO_CONTROLLER;
    p_wpd->gameInfoErr[1] = WPAD_ERR_NO_CONTROLLER;
    p_wpd->stdCmdQueue.cmd = p_wpd->stdCmdQueueList;
    p_wpd->stdCmdQueue.cmdlen = ARRAY_SIZE(p_wpd->stdCmdQueueList);
    p_wpd->extCmdQueue.cmd = p_wpd->extCmdQueueList;
    p_wpd->extCmdQueue.cmdlen = ARRAY_SIZE(p_wpd->extCmdQueueList);
    WPADiClearQueue(&p_wpd->stdCmdQueue);
    WPADiClearQueue(&p_wpd->extCmdQueue);

    p_wpd->isInitingMpls = 0;
    p_wpd->controlMplsBusy = 0;
    p_wpd->mplsCBReadBuf[0] = 0;
    p_wpd->mplsCBReadBuf[1] = 0;
    p_wpd->pendingMplsCommand = 0;
    p_wpd->mplsCBCounter = 3;
    p_wpd->noParseMplsCount = 5;
    p_wpd->controlMplsCB = NULL;
    p_wpd->mplsUptimeMs = 0;

    p_wpd->certChallengeRandomBit = -1;
    p_wpd->certWorkBusy = 0;
    p_wpd->certState = -1;
    p_wpd->certValidityStatus = 0;
    p_wpd->certStateWorkMs = 3000;
    p_wpd->certWorkCounter = 2;
    p_wpd->wmParamOffset = 0;
    p_wpd->certParamPtr = NULL;
    memset(p_wpd->certLintX, 0, sizeof(p_wpd->certLintX));
    memset(p_wpd->certLintY, 0, sizeof(p_wpd->certLintY));
    memset(p_wpd->certLintBig, 0, sizeof(p_wpd->certLintBig));
    p_wpd->certLintBig[0] = 1;
    p_wpd->certLintY[0] = 1;
    p_wpd->certLintX[0] = 1;

    p_wpd->noParseExtCount = 0;
    p_wpd->extErr = WPAD_ERR_NO_CONTROLLER;
    p_wpd->extDevType = WPAD_DEV_NONE;
    p_wpd->extDataLength = 0;
    memset(p_wpd->extDataBuf, 0, sizeof(p_wpd->extDataBuf));

    WPADiClearMemBlock(chan);

    p_wpd->at_0xae4 = 0;
    _wpadExtCnt[chan] = 0;
    _wpadRumbleCnt[chan] = 0;
    p_wpd->integration = -1;
}

static void __wpadInitSub(void) {
    int i;

    __SetSensorBarPower(TRUE);

    for (i = 0; i < 16; i++) {
        _wpadHandle2PortTable[i] = -1;
    }

    for (i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
        _wpdcb[i] = &__rvl_wpadcb[i];
        _wpadIsUsedChannel[i] = 0;
        _wpdcb[i]->connectCallback = NULL;

        __wpadClearControlBlock(i);
        OSInitThreadQueue(&__rvl_wpadcb[i].threadQueue);
        _wpdcb[i]->certMayVerifyByCalibBlock = 0;
        _wpadExtCnt[i] = 0;
        _wpadRumbleCnt[i] = 0;
    }

    _wpadSleepTime = 5;
    _wpadGameCode = OSGetAppGamename();
    _wpadGameType = OSGetAppType();
    _wpadDpdSensitivity = __GetDpdSensitivity();
    _wpadSensorBarPos = __GetSensorBarPosition();
    _wpadRumbleFlag = __GetMotorMode();
    _wpadSpeakerVolume = __GetSpeakerVolume();

    _wpadSenseCnt = 0;
    _wpadCheckCnt = 0;
    _wpadAfhCnt = 0;
    _wpadShutdown = 0;
    _wpadScSetting = 1;
    _wpadAfhChannel = -1;
    _wpadUsedCallback = FALSE;

    OSRegisterVersion(__WPADVersion);

    if (_wpadVSMInit) {
        _wpadVSMInit();
    }
    if (_wpadTRNInit) {
        _wpadTRNInit();
    }
    if (_wpadGTRInit) {
        _wpadGTRInit();
    }
    if (_wpadDRMInit) {
        _wpadDRMInit();
    }
    if (_wpadTKOInit) {
        _wpadTKOInit();
    }
    if (_wpadTBLInit) {
        _wpadTBLInit();
    }
    if (_wpadBLKInit) {
        _wpadBLKInit();
    }
    if (_wpadDRWInit) {
        _wpadDRWInit();
    }

    OSCreateAlarm(&_wpadManageAlarm);
    OSSetPeriodicAlarm(&_wpadManageAlarm, OSGetTime(), OSMillisecondsToTicks(1), __wpadManageHandler0);
}

void WPADInit(void) {
    _wpadStartup = TRUE;

    if (!_wpadRegShutdown) {
        OSRegisterShutdownFunction(&ShutdownFunctionInfo);
        _wpadRegShutdown = TRUE;
    }

    if (WUDInit()) {
        _wpadInitialized = FALSE;
        _wpadOnReconnect = -1;
        _wpadReconnectWait = 50;
        __wpadInitSub();
    }
}

BOOL WPADStartFastSimpleSync(void) {
    return WUDStartFastSyncSimple();
}

BOOL WPADStopSimpleSync(void) {
    return WUDStopSyncSimple();
}

WPADSyncDeviceCallback WPADSetSimpleSyncCallback(WPADSyncDeviceCallback callback) {
    return WUDSetSyncSimpleCallback(callback);
}

void WPADRegisterAllocator(WPADAlloc alloc, WPADFree free) {
    WUDRegisterAllocator(alloc, free);
}

s32 WPADGetStatus(void) {
    return WUDGetStatus();
}

u8 WPADGetRadioSensitivity(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL intrStatus = OSDisableInterrupts();
    u8 radioSensitivity = p_wpd->radioSensitivity;

    OSRestoreInterrupts(intrStatus);
    return radioSensitivity;
}

u8 WPADGetSensorBarPosition(void) {
    BOOL enable;
    u8 pos;

    enable = OSDisableInterrupts();
    pos = _wpadSensorBarPos;
    OSRestoreInterrupts(enable);
    return pos;
}

static BOOL __wpadSendDPDCSB(WPADCmdQueue* queue, BOOL enable, WPADCallback callback) {
    WPADCommand cmd;

    cmd.command = WPAD_HIDREP_DPDCSB;
    cmd.len = 1;
    cmd.data[0] = (u8)(enable ? 4 : 0);
    cmd.callback = callback;

    return __wpadPushCommand(queue, cmd);
}

static BOOL __wpadSendEnableDPD(WPADCmdQueue* queue, BOOL enable, WPADCallback callback) {
    WPADCommand cmd;

    cmd.command = WPAD_HIDREP_ENDPD;
    cmd.len = 1;
    cmd.data[0] = (u8)(enable ? 4 : 0);
    cmd.callback = callback;

    return __wpadPushCommand(queue, cmd);
}

static BOOL __wpadSendGetContStat(WPADCmdQueue* queue, WPADInfo* info, WPADCallback callback) {
    WPADCommand cmd;

    cmd.command = WPAD_HIDREP_GETSTAT;
    cmd.len = 1;
    cmd.data[0] = 0;
    cmd.callback = callback;
    cmd.info = info;

    return __wpadPushCommand(queue, cmd);
}

static BOOL __wpadSendSetPort(WPADCmdQueue* queue, u8 pattern, WPADCallback callback) {
    WPADCommand cmd;

    cmd.command = WPAD_HIDREP_PORT;
    cmd.len = 1;
    cmd.data[0] = (u8)(pattern << 4);
    cmd.callback = callback;

    return __wpadPushCommand(queue, cmd);
}

static void __wpadSetupConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (result == WPAD_ERR_OK) {
        p_wpd->handshakeFinished = TRUE;

        if (p_wpd->connectCallback) {
            p_wpd->connectCallback(chan, result);
        }
    } else {
        WPADiDisconnect(chan, FALSE);
    }
}

static void __wpadAbortConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (result != WPAD_ERR_OK) {
        WPADiClearQueue(&p_wpd->stdCmdQueue);
        WPADiDisconnect(chan, FALSE);
    }
}

static void __wpadCheckIntegrationCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (result == WPAD_ERR_OK && p_wpd->wmReadDataBuf[15] == 5) {
        p_wpd->integration = p_wpd->wmReadDataBuf[10];
    } else if (result == WPAD_ERR_TRANSFER) {
        p_wpd->integration = 0;
    }

    if (p_wpd->integration != 0 && p_wpd->integration != 1) {
        WPADiClearQueue(&p_wpd->stdCmdQueue);
        WPADiDisconnect(chan, FALSE);
    }
}

static void __wpadInitConnectionCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    u16 size;
    u32 addr;
    u8 port;

    if (result == WPAD_ERR_NO_CONTROLLER) {
        return;
    }

    enable = OSDisableInterrupts();
    p_wpd->oldFw = (result == WPAD_ERR_OK) ? TRUE : FALSE;
    p_wpd->status = WPAD_ERR_OK;
    OSRestoreInterrupts(enable);

    size = (u16)((result == WPAD_ERR_OK) ? 20 : 42);
    addr = (u32)((result == WPAD_ERR_OK) ? WM_ADDR_MEM_176C : 0);
    port = (u8)((p_wpd->devType == WPAD_DEV_BALANCE_CHECKER) ? 1 : 1 << chan);

    WPADiSendSetReportType(&p_wpd->stdCmdQueue, WPAD_FMT_CORE_BTN, p_wpd->savePower, __wpadAbortConnectionCallback);
    __wpadSendDPDCSB(&p_wpd->stdCmdQueue, FALSE, __wpadAbortConnectionCallback);
    __wpadSendSetPort(&p_wpd->stdCmdQueue, port, __wpadAbortConnectionCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, sizeof(WPADMEMGameInfo), WM_ADDR_MEM_GAME_INFO_0,
                      __wpadAbortConnectionCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, sizeof(WPADMEMGameInfo), WM_ADDR_MEM_GAME_INFO_1,
                      __wpadAbortConnectionCallback);
    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0xAA, WM_REG_EXTENSION_F0, NULL);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, 16, WM_REG_MPLS_F0, __wpadCheckIntegrationCallback);
    WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, size, addr, __wpadSetupConnectionCallback);
    __wpadSendGetContStat(&p_wpd->stdCmdQueue, NULL, NULL);
}

static s32 __wpadRetrieveChannel(WUDDevInfo* info) {
    u8* addr;
    s32 i;
    s32 chan;

    chan = -1;
    addr = _WUDGetDevAddr(info->devHandle);

    if (memcmp(info, "Nintendo RVL-WBC", 16) == 0) {
        chan = WPAD_CHAN3;
        if (_wpdcb[WPAD_CHAN3]->used) {
            btm_remove_acl(addr);
            return -1;
        }
    } else {
        for (i = 0; i < WPAD_MAX_CONTROLLERS; i++) {
            if (WUDIsLatestDevice(i, addr) && !_wpadIsUsedChannel[i]) {
                chan = i;
                break;
            }

            if (!_wpadIsUsedChannel[i] && chan < 0) {
                chan = i;
            }
        }
    }

    if (!WUDIsLatestDevice(chan, addr)) {
        WUDSetDeviceHistory(chan, addr);
    }

    _wpadIsUsedChannel[chan] = 1;
    return chan;
}

static void __wpadConnectionCallback(WUDDevInfo* info, u8 open) {
    u8 handle = info->devHandle;
    WPADControlBlock* p_wpd;
    WPADCommand cmd;
    BOOL setup;
    s32 chan;

    if (open) {
        chan = __wpadRetrieveChannel(info);
        if (chan < 0) {
            return;
        }

        _wpadHandle2PortTable[handle] = (s8)chan;
        __wpadClearControlBlock(chan);
        p_wpd = _wpdcb[chan];

        if (memcmp(info, "Nintendo RVL-CNT", 16) == 0) {
            p_wpd->devType = WPAD_DEV_CORE;
            p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
        } else if (memcmp(info, "Nintendo RVL-WBC", 16) == 0 && WUDiIsWBCEnabled()) {
            p_wpd->devType = WPAD_DEV_BALANCE_CHECKER;
            p_wpd->dataFormat = WPAD_FMT_BALANCE_CHECKER;
        } else {
            p_wpd->devType = WPAD_DEV_FUTURE;
            p_wpd->dataFormat = WPAD_FMT_CORE_BTN;
        }

        p_wpd->devHandle = (s8)handle;
        p_wpd->used = TRUE;
        p_wpd->status = WPAD_ERR_OK;
        p_wpd->radioSensitivity = 100;
        p_wpd->disconnect = 0;
        p_wpd->extState = 0;
        p_wpd->savedDevType = p_wpd->devType;
        WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->wmReadDataBuf, 1, WM_ADDR_MEM_1770, __wpadInitConnectionCallback);
        __SetScreenSaverFlag(TRUE);
    } else {
        chan = _wpadHandle2PortTable[handle];
        _wpadHandle2PortTable[handle] = -1;

        if (chan != -1) {
            p_wpd = _wpdcb[chan];
            p_wpd->status = WPAD_ERR_NO_CONTROLLER;

            if (p_wpd->cmdBlkCallback) {
                p_wpd->cmdBlkCallback(chan, WPAD_ERR_NO_CONTROLLER);
            } else if (p_wpd->memBlock.cb) {
                ((WPADCallback)p_wpd->memBlock.cb)(chan, WPAD_ERR_NO_CONTROLLER);
            }

            while (__wpadGetCommand(&p_wpd->stdCmdQueue, &cmd)) {
                if (cmd.callback) {
                    cmd.callback(chan, WPAD_ERR_NO_CONTROLLER);
                }
                __wpadPopCommand(&p_wpd->stdCmdQueue);
            }

            if (p_wpd->samplingBufs_ptr) {
                WPADSetAutoSamplingBuf(chan, p_wpd->samplingBufs_ptr, p_wpd->samplingBufLength);
            }

            setup = p_wpd->handshakeFinished;
            __wpadClearControlBlock(chan);
            _wpadIsUsedChannel[chan] = 0;

            if (setup && p_wpd->connectCallback) {
                p_wpd->connectCallback(chan, WPAD_ERR_NO_CONTROLLER);
            }
        }
    }
}

static void __wpadReceiveCallback(u8 handle, u8* p_rpt, u16 len) {
    u8 chan;

    if (handle <= 16) {
        chan = (u8)_wpadHandle2PortTable[handle];
        if (chan < WPAD_MAX_CONTROLLERS) {
            WPADiHIDParser(chan, p_rpt);
        }
    }
}

void WPADGetAccGravityUnit(s32 chan, u32 type, WPADAcc* acc) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;

    enable = OSDisableInterrupts();
    if (acc) {
        switch (type) {
        case WPAD_DEV_CORE:
            acc->x = (s16)(p_wpd->devConf.acc_1g.x - p_wpd->devConf.acc_0g.x);
            acc->y = (s16)(p_wpd->devConf.acc_1g.y - p_wpd->devConf.acc_0g.y);
            acc->z = (s16)(p_wpd->devConf.acc_1g.z - p_wpd->devConf.acc_0g.z);
            break;

        case WPAD_DEV_FS:
            acc->x = (s16)(p_wpd->extConf.fs.acc_1g.x - p_wpd->extConf.fs.acc_0g.x);
            acc->y = (s16)(p_wpd->extConf.fs.acc_1g.y - p_wpd->extConf.fs.acc_0g.y);
            acc->z = (s16)(p_wpd->extConf.fs.acc_1g.z - p_wpd->extConf.fs.acc_0g.z);
            break;
        }
    }
    OSRestoreInterrupts(enable);
}

static void __wpadDisconnectCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (result != WPAD_ERR_NO_CONTROLLER) {
        BTA_HhClose((u8)p_wpd->devHandle);
    }
}

void WPADDisconnect(s32 chan) {
    if (WPADiGetStatus(chan) != WPAD_ERR_NO_CONTROLLER) {
        WUDSetDeviceHistory(chan, NULL);
        WPADiDisconnect(chan, TRUE);
    }
}

s32 WPADProbe(s32 chan, u32* devType) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    s32 status;
    BOOL enable = OSDisableInterrupts();
    if (devType != NULL) {
        *devType = p_wpd->devType;
    }
    status = p_wpd->status;
    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (p_wpd->devType == WPAD_DEV_NONE) {
            status = WPAD_ERR_NO_CONTROLLER;
        } else if (!p_wpd->handshakeFinished) {
            status = WPAD_ERR_BUSY;
        }
    }
    OSRestoreInterrupts(enable);
    return status;
}

WPADSamplingCallback WPADSetSamplingCallback(s32 chan, WPADSamplingCallback cb) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADSamplingCallback prev;
    BOOL enable;

    if (_wpadUsedCallback) {
        OSReport("WARNING: Overwritten the callback needed by KPAD.\n");
        OSReport("         Please call KPADSetSamplingCallback instead of WPADSetSamplingCallback.\n");
    }

    enable = OSDisableInterrupts();
    prev = p_wpd->samplingCallback;
    p_wpd->samplingCallback = cb;
    OSRestoreInterrupts(enable);
    return prev;
}

WPADConnectCallback WPADSetConnectCallback(s32 chan, WPADConnectCallback cb) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADConnectCallback prev;
    BOOL enable;

    if (_wpadUsedCallback) {
        OSReport("WARNING: Overwritten the callback needed by KPAD.\n");
        OSReport("         Please call KPADSetConnectCallback instead of WPADSetConnectCallback.\n");
    }

    enable = OSDisableInterrupts();
    prev = p_wpd->connectCallback;
    p_wpd->connectCallback = cb;
    OSRestoreInterrupts(enable);
    return prev;
}

WPADExtensionCallback WPADSetExtensionCallback(s32 chan, WPADExtensionCallback cb) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADExtensionCallback prev;
    BOOL enable;

    enable = OSDisableInterrupts();
    prev = p_wpd->extensionCallback;
    p_wpd->extensionCallback = cb;
    OSRestoreInterrupts(enable);
    return prev;
}

u32 WPADGetDataFormat(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();
    u32 fmt;

    fmt = p_wpd->dataFormat;
    OSRestoreInterrupts(enable);
    return fmt;
}

s32 WPADSetDataFormat(s32 chan, u32 fmt) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 status;
    BOOL setup;
    u32 prevFmt;

    enable = OSDisableInterrupts();
    setup = p_wpd->handshakeFinished;
    status = p_wpd->status;
    prevFmt = p_wpd->dataFormat;
    OSRestoreInterrupts(enable);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return WPAD_ERR_NO_CONTROLLER;
    }

    if (!setup) {
        return WPAD_ERR_BUSY;
    }

    if (prevFmt == fmt) {
        return WPAD_ERR_OK;
    }

    if (WPADiSendSetReportType(&p_wpd->stdCmdQueue, fmt, p_wpd->savePower, NULL)) {
        enable = OSDisableInterrupts();
        p_wpd->dataFormat = fmt;
        p_wpd->interleaveFlags = 0;
        OSRestoreInterrupts(enable);
        return WPAD_ERR_OK;
    }

    return WPAD_ERR_BUSY;
}

static void __wpadInfoCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (p_wpd->getInfoCB) {
        p_wpd->getInfoCB(chan, result);
    }

    p_wpd->getInfoCB = NULL;
    p_wpd->getInfoBusy = 0;
}

s32 WPADGetInfoAsync(s32 chan, WPADInfo* info, WPADCallback callback) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL setup;
    s32 status;
    u8 busy;

    enable = OSDisableInterrupts();
    setup = p_wpd->handshakeFinished;
    status = p_wpd->status;
    busy = p_wpd->getInfoBusy;
    OSRestoreInterrupts(enable);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup || busy) {
            status = WPAD_ERR_BUSY;
        } else {
            enable = OSDisableInterrupts();
            p_wpd->getInfoBusy = 1;
            p_wpd->getInfoCB = callback;
            OSRestoreInterrupts(enable);

            if (__wpadSendGetContStat(&p_wpd->stdCmdQueue, info, __wpadInfoCallback)) {
                status = WPAD_ERR_OK;
            } else {
                status = WPAD_ERR_BUSY;
                enable = OSDisableInterrupts();
                p_wpd->getInfoBusy = 0;
                p_wpd->getInfoCB = NULL;
                OSRestoreInterrupts(enable);
            }
        }
    }

    if (status != WPAD_ERR_OK && callback) {
        callback(chan, status);
    }

    return status;
}

void WPADControlMotor(s32 chan, u32 command) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL needed = FALSE;
    s32 status;

    enable = OSDisableInterrupts();
    status = p_wpd->status;

    if (status == WPAD_ERR_NO_CONTROLLER) {
        OSRestoreInterrupts(enable);
        return;
    }

    if (_wpadRumbleFlag == FALSE) {
        if (command != WPAD_MOTOR_STOP || p_wpd->motorRunning != TRUE) {
            OSRestoreInterrupts(enable);
            return;
        }
    }

    if ((command == WPAD_MOTOR_STOP && p_wpd->motorRunning == FALSE) || (command == WPAD_MOTOR_RUMBLE && p_wpd->motorRunning == TRUE)) {
        OSRestoreInterrupts(enable);
        return;
    }

    p_wpd->motorRunning = (command == WPAD_MOTOR_STOP) ? FALSE : TRUE;
    p_wpd->motorBusy = TRUE;
    OSRestoreInterrupts(enable);
}

void WPADEnableMotor(BOOL enable) {
    BOOL intr = OSDisableInterrupts();
    _wpadRumbleFlag = enable;
    OSRestoreInterrupts(intr);
}

BOOL WPADIsMotorEnabled(void) {
    BOOL result;
    BOOL enable = OSDisableInterrupts();
    result = _wpadRumbleFlag;
    OSRestoreInterrupts(enable);
    return result;
}

s32 WPADControlLed(s32 chan, u8 pattern, WPADCallback callback) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL setup;
    s32 status;

    ASSERT(chan >= WPAD_CHAN0 && chan < WPAD_MAX_CONTROLLERS);
    ASSERT(p_wpd != NULL);

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup) {
            status = WPAD_ERR_BUSY;
        } else {
            status = __wpadSendSetPort(&p_wpd->stdCmdQueue, pattern, callback) ? WPAD_CESUCCESS : WPAD_CEBUSY;
        }
    }

    if (status != WPAD_ERR_OK && callback) {
        callback(chan, status);
    }

    return status;
}

BOOL WPADSaveConfig(WPADFlushCallback callback) {
    BOOL result = TRUE;
    BOOL enable;
    u8 volume;
    u8 mode;

    if (SCCheckStatus() != 0) {
        return FALSE;
    }

    enable = OSDisableInterrupts();
    volume = _wpadSpeakerVolume;
    mode = (u8)((_wpadRumbleFlag) ? 1 : 0);
    OSRestoreInterrupts(enable);

    result &= SCSetWpadSpeakerVolume(volume);
    result &= SCSetWpadMotorMode(mode);

    if (result) {
        SCFlushAsync(callback);
    } else if (callback) {
        callback(2);
    }
    return result;
}

void WPADRead(s32 chan, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL intrStatus;
    u8 rxBufIndex;
    WPADStatus* rxStatus;
    u32 fmtSize;


    intrStatus = OSDisableInterrupts();

    rxBufIndex = p_wpd->rxBufIndex != 0 ? 0 : 1;
    rxStatus = (WPADStatus*)&p_wpd->rxBufs[rxBufIndex];
    fmtSize = __wpadFmt2Size(p_wpd->dataFormat);

    if (rxStatus->err != WPAD_ESUCCESS)
        fmtSize = sizeof(WPADStatus);

    memcpy(status, rxStatus, fmtSize);

    OSRestoreInterrupts(intrStatus);
}

void WPADSetAutoSamplingBuf(s32 chan, void* buf, u32 cnt) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s8 err;
    u32 size;
    s32 i;

    enable = OSDisableInterrupts();
    err = (s8)((p_wpd->status == WPAD_ERR_NO_CONTROLLER) ? WPAD_ERR_NO_CONTROLLER : WPAD_ERR_INVALID);
    size = __wpadFmt2Size(p_wpd->dataFormat);

    if (buf) {
        memset(buf, 0, size * cnt);

        for (i = 0; i < cnt; i++) {
            ((WPADStatus*)((u8*)buf + i * size))->err = err;
        }

        p_wpd->samplingBufIndex = -1;
        p_wpd->samplingBufLength = cnt;
    }

    p_wpd->samplingBufs_ptr = buf;
    OSRestoreInterrupts(enable);
}

void WPADiExcludeButton(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();
    WPADStatus* status = (WPADStatus*)&p_wpd->rxBufs[(u8)(p_wpd->rxBufIndex == 0)];

    if ((status->button & WPAD_BTN_HCURSOR_MASK) == WPAD_BTN_HCURSOR_MASK) {
        status->button &= ~WPAD_BUTTON_RIGHT;
    }

    if ((status->button & WPAD_BTN_VCURSOR_MASK) == WPAD_BTN_VCURSOR_MASK) {
        status->button &= ~WPAD_BUTTON_DOWN;
    }

    if (p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
        p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD || p_wpd->dataFormat == WPAD_FMT_GUITAR ||
        p_wpd->dataFormat == WPAD_FMT_DRUM || p_wpd->dataFormat == WPAD_FMT_TAIKO) {
        WPADCLStatus* cl = (WPADCLStatus*)status;

        if ((cl->clButton & WPAD_CLB_HCURSOR_MASK) == WPAD_CLB_HCURSOR_MASK) {
            cl->clButton &= ~WPAD_CL_BUTTON_RIGHT;
        }

        if ((cl->clButton & WPAD_CLB_VCURSOR_MASK) == WPAD_CLB_VCURSOR_MASK) {
            cl->clButton &= ~WPAD_CL_BUTTON_DOWN;
        }
    }

    if (p_wpd->dataFormat == WPAD_FMT_TRAIN) {
        WPADTRStatus* tr = (WPADTRStatus*)status;

        if ((tr->trButton & WPAD_CLB_HCURSOR_MASK) == WPAD_CLB_HCURSOR_MASK) {
            tr->trButton &= ~WPAD_CL_BUTTON_RIGHT;
        }

        if ((tr->trButton & WPAD_CLB_VCURSOR_MASK) == WPAD_CLB_VCURSOR_MASK) {
            tr->trButton &= ~WPAD_CL_BUTTON_DOWN;
        }
    }

    OSRestoreInterrupts(enable);
}

void WPADiCopyOut(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();
    WPADStatus* p_data = (WPADStatus*)&p_wpd->rxBufs[(u8)(p_wpd->rxBufIndex == 0)];
    u32 size = __wpadFmt2Size(p_wpd->dataFormat);
    u8* dst;

    if (p_wpd->samplingBufs_ptr) {
        p_wpd->samplingBufIndex++;
        if (p_wpd->samplingBufIndex >= p_wpd->samplingBufLength) {
            p_wpd->samplingBufIndex = 0;
        }

        dst = (u8*)p_wpd->samplingBufs_ptr + p_wpd->samplingBufIndex * size;
        if (p_data->err != WPAD_ERR_OK) {
            size = sizeof(WPADStatus);
        }

        memcpy(dst, p_data, size);
    }

    if (p_wpd->samplingCallback) {
        p_wpd->samplingCallback(chan);
    }

    p_wpd->packetCnt++;
    OSRestoreInterrupts(enable);
}

BOOL WPADIsSpeakerEnabled(s32 chan) {
    BOOL state;
    BOOL enable;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    enable = OSDisableInterrupts();
    state = p_wpd->info.speaker;
    OSRestoreInterrupts(enable);
    return state;
}

static BOOL WPADiSendMuteSpeaker(WPADCmdQueue* queue, BOOL enable, WPADCallback callback) {
    WPADCommand cmd;
    BOOL result;
    cmd.command = WPAD_HIDREP_MUTE;
    cmd.len = 1;
    cmd.data[0] = (u8)((enable) ? (u8)4 : (u8)0);
    cmd.callback = callback;
    result = __wpadPushCommand(queue, cmd);
    return result;
}

static BOOL WPADiSendEnableSpeaker(WPADCmdQueue* queue, BOOL enable, WPADCallback callback) {
    WPADCommand cmd;
    BOOL result;
    cmd.command = WPAD_HIDREP_ENSPK;
    cmd.len = 1;
    cmd.data[0] = (u8)((enable) ? (u8)4 : (u8)0);
    cmd.callback = callback;
    result = __wpadPushCommand(queue, cmd);
    return result;
}

s32 WPADControlSpeaker(s32 chan, u32 command, WPADCallback callback) {
    BOOL enable;
    BOOL spk;
    BOOL setup;
    s32 result;
    u8 initCmd[] = {0x00, 0x00, 0xd0, 0x07, 0x40, 0x0c, 0x0e};
    WPADControlBlock* p_wpd = _wpdcb[chan];

    enable = OSDisableInterrupts();
    spk = p_wpd->info.speaker;
    result = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (result != WPAD_ERR_NO_CONTROLLER) {
        if (!setup) {
            result = WPAD_ERR_BUSY;
        } else if (command == 0) {
            if (!spk) {
                result = WPAD_ERR_OK;
            } else {
                enable = OSDisableInterrupts();
                if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 5)) {
                    WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
                    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, SPK_DERESET, SPK_RST_REG, NULL);
                    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, SPK_CLK_OFF, SPK_CLK_REG, NULL);
                    WPADiSendEnableSpeaker(&p_wpd->stdCmdQueue, FALSE, NULL);
                    __wpadSendGetContStat(&p_wpd->stdCmdQueue, NULL, callback);
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                } else {
                    result = WPAD_ERR_BUSY;
                }
                OSRestoreInterrupts(enable);
            }
        } else {
            switch (command) {
            case 1:
            case 5:
                enable = OSDisableInterrupts();
                if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 7)) {
                    WPADiSendEnableSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
                    WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, NULL);
                    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, SPK_CLK_ON, SPK_CLK_REG, NULL);
                    WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, SPK_RESET, SPK_RST_REG, NULL);
                    initCmd[4] = _wpadSpeakerVolume;
                    WPADiSendWriteData(&p_wpd->stdCmdQueue, initCmd, sizeof(initCmd), SPK_RST_REG, NULL);
                    WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, FALSE, NULL);
                    __wpadSendGetContStat(&p_wpd->stdCmdQueue, NULL, callback);
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                } else {
                    result = WPAD_ERR_BUSY;
                }
                OSRestoreInterrupts(enable);
                break;

            case 2:
                if (!WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, TRUE, callback)) {
                    result = WPAD_ERR_BUSY;
                } else {
                    return WPAD_ERR_OK;
                }
                break;

            case 3:
                if (!WPADiSendMuteSpeaker(&p_wpd->stdCmdQueue, FALSE, callback)) {
                    result = WPAD_ERR_BUSY;
                } else {
                    return WPAD_ERR_OK;
                }
                break;

            case 4:
                if (!WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, SPK_CTRL_PLAY, SPK_CTRL_REG, callback)) {
                    result = WPAD_ERR_BUSY;
                } else {
                    return WPAD_ERR_OK;
                }
                break;
            }
        }
    }

    if (callback) {
        callback(chan, result);
    }

    return result;
}

u8 WPADGetSpeakerVolume(void) {
    BOOL enable;
    u8 vol;

    enable = OSDisableInterrupts();
    vol = _wpadSpeakerVolume;
    OSRestoreInterrupts(enable);

    return vol;
}

void WPADSetSpeakerVolume(u8 volume) {
    BOOL enable = OSDisableInterrupts();

    _wpadSpeakerVolume = __ClampSpeakerVolume(volume);
    OSRestoreInterrupts(enable);
}

static u16 __wpadGetBTEBufferStatus(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 status;
    s8 handle;

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    handle = p_wpd->devHandle;
    OSRestoreInterrupts(enable);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return 0;
    } else {
        return _WUDGetQueuedSize(handle);
    }
}

static u16 __wpadGetBTMBufferStatus(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 status;
    s8 handle;

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    handle = p_wpd->devHandle;
    OSRestoreInterrupts(enable);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return 0;
    } else {
        return _WUDGetNotAckedSize(handle);
    }
}

static BOOL __wpadIsBusyStream(s32 chan) {
    BOOL intrStatus;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8 radioQuality;
    u32 devType;
    u8 bufferStatus;
    u16 bteBufferStatus;
    u16 btmBufferStatus;
    u8 audioFrames;
    s8 queueSize;
    u8 linkNumber;

    intrStatus = OSDisableInterrupts();

    radioQuality = p_wpd->radioQuality;
    devType = p_wpd->devType;
    bufferStatus = WUDGetBufferStatus();

    queueSize = __wpadGetQueueSize(&p_wpd->stdCmdQueue);

    bteBufferStatus = __wpadGetBTEBufferStatus(chan);
    btmBufferStatus = __wpadGetBTMBufferStatus(chan);
    audioFrames = p_wpd->audioFrames;

    linkNumber = _WUDGetLinkNumber();

    OSRestoreInterrupts(intrStatus);

    if (radioQuality != WPAD_RADIO_QUALITY_GOOD || btmBufferStatus > 3 || bufferStatus == 10 ||
        bufferStatus >= linkNumber * 2 + 2 || devType == WPAD_DEV_INITIALIZING || queueSize >= 21 ||
        audioFrames >= 1)
    {
        return TRUE;
    } else {
        return FALSE;
    }
}

BOOL WPADCanSendStreamData(s32 chan) {
    BOOL enable;
    BOOL setup;
    s32 status;
    WPADControlBlock* p_wpd = _wpdcb[chan];

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if ((status == WPAD_ERR_NO_CONTROLLER) || (setup == FALSE) || (__wpadIsBusyStream(chan))) {
        return FALSE;
    } else {
        return TRUE;
    }
}

static BOOL WPADiSendStreamData(WPADCmdQueue* queue, void* p_buf, u16 len) {
    WPADCommand cmd;
    BOOL result;
    u8 length = (u8)(len << 3);

    cmd.command = WPAD_HIDREP_STRM;
    cmd.len = 21;
    cmd.data[0] = length;
    cmd.callback = NULL;
    memcpy(cmd.data + 1, p_buf, len);
    result = __wpadPushCommand(queue, cmd);
    return result;
}

s32 WPADSendStreamData(s32 chan, void* p_buf, u16 len) {
    BOOL busy;
    BOOL enable;
    BOOL setup;
    s32 status;
    WPADControlBlock* p_wpd = _wpdcb[chan];


    enable = OSDisableInterrupts();
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (status == WPAD_ERR_NO_CONTROLLER) {
        return WPAD_ERR_NO_CONTROLLER;
    }

    if (!setup) {
        return WPAD_ERR_BUSY;
    }

    if (__wpadIsBusyStream(chan)) {
        return WPAD_ERR_BUSY;
    }

    if (!WPADiSendStreamData(&p_wpd->stdCmdQueue, p_buf, len)) {
        return WPAD_ERR_BUSY;
    }
    enable = OSDisableInterrupts();
    p_wpd->audioFrames++;
    OSRestoreInterrupts(enable);
    return WPAD_ERR_OK;
}

u8 WPADGetDpdSensitivity(void) {
    BOOL enable;
    u8 sens;

    enable = OSDisableInterrupts();
    sens = _wpadDpdSensitivity;
    OSRestoreInterrupts(enable);
    return sens;
}

BOOL WPADIsDpdEnabled(s32 chan) {
    BOOL state;
    BOOL enable;
    WPADControlBlock* p_wpd = _wpdcb[chan];

    enable = OSDisableInterrupts();
    state = p_wpd->info.dpd;
    OSRestoreInterrupts(enable);
    return state;
}

static void __wpadDpdCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->currentDpdCommand = p_wpd->pendingDpdCommand;
    p_wpd->dpdBusy = 0;
    p_wpd->info.dpd = p_wpd->pendingDpdCommand ? TRUE : FALSE;
}

s32 WPADControlDpd(s32 chan, u32 command, WPADCallback callback) {
    static const u8 cfg1[5][9] = {
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0x64, 0x00, 0xfe},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0x96, 0x00, 0xb4},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0xaa, 0x00, 0x64},
        {0x02, 0x00, 0x00, 0x71, 0x01, 0x00, 0xc8, 0x00, 0x36},
        {0x07, 0x00, 0x00, 0x71, 0x01, 0x00, 0x72, 0x00, 0x20},
    };
    static const u8 cfg2[5][2] = {
        {0xfd, 0x05}, {0xb3, 0x04}, {0x63, 0x03}, {0x35, 0x03}, {0x1f, 0x03},
    };
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL dpd;
    BOOL setup;
    u8 pending;
    s32 status;

    enable = OSDisableInterrupts();
    dpd = p_wpd->info.dpd;
    pending = p_wpd->pendingDpdCommand;
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup) {
            status = WPAD_ERR_BUSY;
        } else if (command == WPAD_DPD_DISABLE) {
            if (!dpd) {
                status = WPAD_ERR_OK;
            } else {
                enable = OSDisableInterrupts();

                if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 3)) {
                    p_wpd->pendingDpdCommand = (u8)command;
                    __wpadSendEnableDPD(&p_wpd->stdCmdQueue, FALSE, NULL);
                    __wpadSendDPDCSB(&p_wpd->stdCmdQueue, FALSE, __wpadDpdCallback);
                    __wpadSendGetContStat(&p_wpd->stdCmdQueue, NULL, callback);
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                }

                status = WPAD_ERR_BUSY;
                OSRestoreInterrupts(enable);
            }
        } else if (command != pending) {
            enable = OSDisableInterrupts();

            if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 8)) {
                p_wpd->pendingDpdCommand = (u8)command;
                p_wpd->dpdBusy = 1;
                __wpadSendEnableDPD(&p_wpd->stdCmdQueue, TRUE, NULL);
                __wpadSendDPDCSB(&p_wpd->stdCmdQueue, TRUE, NULL);
                WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 1, WM_REG_DPD_30, NULL);
                WPADiSendWriteData(&p_wpd->stdCmdQueue, (void*)cfg1[_wpadDpdSensitivity - 1], 9, WM_REG_DPD_CONFIG_BLOCK_1,
                                   NULL);
                WPADiSendWriteData(&p_wpd->stdCmdQueue, (void*)cfg2[_wpadDpdSensitivity - 1], 2, WM_REG_DPD_CONFIG_BLOCK_2,
                                   NULL);
                WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, (u8)command, WM_REG_DPD_DATA_FORMAT, NULL);
                WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 8, WM_REG_DPD_30, __wpadDpdCallback);
                __wpadSendGetContStat(&p_wpd->stdCmdQueue, NULL, callback);
                OSRestoreInterrupts(enable);
                return WPAD_ERR_OK;
            }

            status = WPAD_ERR_BUSY;
            OSRestoreInterrupts(enable);
        }
    }

    if (callback) {
        callback(chan, status);
    }

    return status;
}

s32 WPADControlBLC(s32 chan, u8 command, WPADCallback callback) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL setup;
    s32 status;
    u8 data[7];

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup || !WUDiIsWBCEnabled()) {
            status = WPAD_ERR_BUSY;
        } else {
            data[0] = data[1] = data[2] = 0xAA;
            data[3] = 0x55;
            data[4] = data[5] = data[6] = command;

            enable = OSDisableInterrupts();
            switch (command) {
            case 0xAA:
                if (WPADiIsAvailableCmdQueue(&p_wpd->stdCmdQueue, 4)) {
                    WPADWriteExtReg(chan, data, 7, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                    WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                    WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, NULL);
                    WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, callback);
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                }
                status = WPAD_ERR_BUSY;
                break;

            case 0x55:
                status = WPADWriteExtReg(chan, data, 7, WPAD_EXT_REG_EXTENSION, 0xF1, callback);
                if (status == WPAD_ERR_OK) {
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                }
                break;

            case 0:
                status = WPADWriteExtReg(chan, data, 1, WPAD_EXT_REG_EXTENSION, 0xF1, callback);
                if (status == WPAD_ERR_OK) {
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                }
                break;

            default:
                status = WPAD_ERR_BUSY;
                break;
            }
            OSRestoreInterrupts(enable);
        }
    }

    if (callback) {
        callback(chan, status);
    }

    return status;
}

u8 WPADiGetMplsStatus(s32 chan) {
    u8 mode = 0;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();

    if (IS_MPLS_DEV(p_wpd->devType)) {
        mode = p_wpd->devMode;
    }

    OSRestoreInterrupts(enable);
    return mode;
}

static void __wpadMplsCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADCallback callback;
    u32 addr;

    switch (p_wpd->mplsCBState) {
    case 1:
        if (result == WPAD_ERR_OK) {
            if (!IS_MPLS_DEV(p_wpd->mplsCBReadBuf[1])) {
                p_wpd->mplsCBCounter--;
                if (p_wpd->mplsCBCounter == 0) {
                    result = WPAD_ERR_TRANSFER;
                } else {
                    if (p_wpd->mplsCBCounter > 1) {
                        p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
                    } else {
                        p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    }
                    result = !WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->mplsCBReadBuf, 2, p_wpd->mplsCBReadAddress,
                                                __wpadMplsCallback)
                                 ? WPAD_CEBUSY
                                 : WPAD_CESUCCESS;
                }
            } else {
                addr = (p_wpd->mplsCBReadAddress & ~0xFF) | 0xF0;

                if (addr == WM_REG_MPLS_F0) {
                    p_wpd->mplsCBState = 3;
                    result = !WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0x55, addr, __wpadMplsCallback) ? WPAD_CEBUSY
                                                                                                        : WPAD_CESUCCESS;
                } else if (p_wpd->mplsCBReadBuf[0] == p_wpd->pendingMplsCommand) {
                    p_wpd->mplsCBState = 0;
                } else if (--p_wpd->mplsCBCounter != 0) {
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    result = !WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->mplsCBReadBuf, 2, p_wpd->mplsCBReadAddress,
                                                __wpadMplsCallback)
                                 ? WPAD_CEBUSY
                                 : WPAD_CESUCCESS;
                } else {
                    p_wpd->mplsCBState = 6;
                    result = !WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0, WM_REG_EXTENSION_DEV_MODE, __wpadMplsCallback)
                                 ? WPAD_CEBUSY
                                 : WPAD_CESUCCESS;
                }
            }
        } else if (result == WPAD_ERR_TRANSFER) {
            if (p_wpd->mplsCBCounter != 0) {
                p_wpd->mplsCBCounter--;
                if (p_wpd->mplsCBCounter > 1) {
                    p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
                } else {
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                }
                result = !WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->mplsCBReadBuf, 2, p_wpd->mplsCBReadAddress,
                                            __wpadMplsCallback)
                             ? WPAD_CEBUSY
                             : WPAD_CESUCCESS;
            }
        }
        break;

    case 2:
        if (result == WPAD_ERR_OK) {
            if (IS_MPLS_DEV(p_wpd->mplsCBReadBuf[1])) {
                p_wpd->mplsCBState = 7;
                result = !WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0, WM_REG_EXTENSION_DEV_MODE, __wpadMplsCallback)
                             ? WPAD_CEBUSY
                             : WPAD_CESUCCESS;
            } else {
                result = WPAD_ERR_TRANSFER;
            }
        }
        break;

    case 3:
        if (result == WPAD_ERR_OK) {
            p_wpd->mplsCBState = 4;
            result = !WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, p_wpd->pendingMplsCommand, WM_REG_MPLS_DEV_MODE,
                                            __wpadMplsCallback)
                         ? WPAD_CEBUSY
                         : WPAD_CESUCCESS;
        }
        break;

    case 4:
        if (result == WPAD_ERR_OK) {
            p_wpd->isInitingMpls = 1;
            p_wpd->mplsCBState = 0;
        }
        break;

    case 5:
        if (result == WPAD_ERR_OK) {
            if (IS_MPLS_DEV(p_wpd->mplsCBReadBuf[1])) {
                p_wpd->mplsCBState = 8;
                result = !WPADiSendWriteDataCmd(&p_wpd->stdCmdQueue, 0, WM_REG_EXTENSION_F2, __wpadMplsCallback)
                             ? WPAD_CEBUSY
                             : WPAD_CESUCCESS;
            } else {
                result = WPAD_ERR_TRANSFER;
            }
        }
        break;

    case 6:
        if (result == WPAD_ERR_OK) {
            p_wpd->mplsCBCounter = 4;
            p_wpd->mplsCBState = 1;
            result = !WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->mplsCBReadBuf, 1, WM_REG_MPLS_ID_BYTE, __wpadMplsCallback)
                         ? WPAD_CEBUSY
                         : WPAD_CESUCCESS;
        }
        break;

    case 7:
        result = WPAD_ERR_OK;
    case 8:
        p_wpd->mplsCBState = 0;
        break;
    }

    if (p_wpd->mplsCBState == 0 || result != WPAD_ERR_OK) {
        callback = p_wpd->controlMplsCB;
        p_wpd->controlMplsBusy = 0;
        p_wpd->controlMplsCB = NULL;

        if (callback) {
            callback(chan, result);
        }
    }
}

s32 WPADiControlMpls(s32 chan, u32 command, WPADCallback callback) {
    BOOL enable;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL setup;
    BOOL busy;
    s32 status;
    u32 devType;
    u32 devMode;

    enable = OSDisableInterrupts();
    devType = p_wpd->devType;
    devMode = p_wpd->devMode;
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    busy = p_wpd->controlMplsCB ? TRUE : p_wpd->controlMplsBusy;

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup || busy) {
            status = WPAD_ERR_BUSY;
        } else if (p_wpd->certValidityStatus < 0) {
            status = WPAD_ERR_INVALID;
        } else if (command == devMode) {
            status = WPAD_ERR_OK;
        } else if ((IS_MPLS_DEV(devType) && (command == 0 || command == 0x80)) ||
                   (!IS_MPLS_DEV(devType) && (command == 4 || command == 5 || command == 7))) {
            if (command == 0x80 && p_wpd->mplsUptimeMs < 200) {
                status = WPAD_ERR_BUSY;
            } else {
                p_wpd->pendingMplsCommand = (u8)command;
                p_wpd->mplsCBCounter = 4;

                switch ((s32)command) {
                case 0:
                    p_wpd->mplsCBState = 2;
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    break;
                case 0x80:
                    p_wpd->mplsCBState = 5;
                    p_wpd->mplsCBReadAddress = WM_REG_EXTENSION_DEV_MODE;
                    break;
                default:
                    p_wpd->mplsCBState = 1;
                    p_wpd->mplsCBReadAddress = WM_REG_MPLS_DEV_MODE;
                    break;
                }

                if (!WPADiSendReadData(&p_wpd->stdCmdQueue, p_wpd->mplsCBReadBuf, 2, p_wpd->mplsCBReadAddress,
                                       __wpadMplsCallback)) {
                    status = WPAD_ERR_BUSY;
                } else {
                    p_wpd->controlMplsBusy = 1;
                    p_wpd->controlMplsCB = callback;
                    OSRestoreInterrupts(enable);
                    return WPAD_ERR_OK;
                }
            }
        } else {
            status = WPAD_ERR_INVALID;
        }
    }

    OSRestoreInterrupts(enable);

    if (callback) {
        callback(chan, status);
    }

    return status;
}

void WPADiGetMplsCalibration(s32 chan, WPADMplsCalibration* high, WPADMplsCalibration* low) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();

    if (high && low) {
        *high = p_wpd->extConf.mpls.high;
        *low = p_wpd->extConf.mpls.low;
    }

    OSRestoreInterrupts(enable);
}

BOOL WPADiSendSetReportType(WPADCmdQueue* queue, u32 fmt, BOOL savePower, WPADCallback callback) {
    WPADCommand cmd;

    cmd.command = WPAD_HIDREP_REPTYPE;
    cmd.len = 2;
    cmd.data[0] = (u8)(savePower ? 0 : 4);
    cmd.callback = callback;

    switch (fmt) {
    case WPAD_FMT_CORE_BTN:
        cmd.data[1] = RPTID_DATA_BTN;
        break;
    case WPAD_FMT_CORE_BTN_ACC:
        cmd.data[1] = RPTID_DATA_BTN_ACC;
        break;
    case WPAD_FMT_CORE_BTN_ACC_DPD:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD12;
        break;
    case WPAD_FMT_FS_BTN:
        cmd.data[1] = RPTID_DATA_BTN_EXT8;
        break;
    case WPAD_FMT_FS_BTN_ACC:
        cmd.data[1] = RPTID_DATA_BTN_ACC_EXT16;
        break;
    case WPAD_FMT_FS_BTN_ACC_DPD:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_CLASSIC_BTN:
        cmd.data[1] = RPTID_DATA_BTN_EXT8;
        break;
    case WPAD_FMT_CLASSIC_BTN_ACC:
        cmd.data[1] = RPTID_DATA_BTN_ACC_EXT16;
        break;
    case WPAD_FMT_CLASSIC_BTN_ACC_DPD:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_BTN_ACC_DPD_EXTENDED:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD18_1;
        break;
    case WPAD_FMT_TRAIN:
        cmd.data[1] = RPTID_DATA_BTN_EXT8;
        break;
    case WPAD_FMT_GUITAR:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_DRUM:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_TURNTABLE:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_BULK:
        cmd.data[1] = RPTID_DATA_BTN_ACC_EXT16;
        break;
    case WPAD_FMT_UNK_20:
        cmd.data[1] = RPTID_DATA_BTN_ACC_EXT16;
        break;
    case WPAD_FMT_BALANCE_CHECKER:
        cmd.data[1] = RPTID_DATA_BTN_EXT19;
        break;
    case WPAD_FMT_VSM:
        cmd.data[1] = RPTID_DATA_BTN_ACC_EXT16;
        break;
    case WPAD_FMT_TAIKO:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    case WPAD_FMT_MOTION_PLUS:
        cmd.data[1] = RPTID_DATA_BTN_ACC_DPD10_EXT9;
        break;
    }

    return __wpadPushCommand(queue, cmd);
}

BOOL WPADiSendWriteDataCmd(WPADCmdQueue* queue, u8 cmd, u32 addr, WPADCallback callback) {
    return WPADiSendWriteData(queue, &cmd, 1, addr, callback);
}

BOOL WPADiSendWriteData(WPADCmdQueue* queue, void* p_buf, u16 len, u32 addr, WPADCallback callback) {
    WPADCommand cmd;
    BOOL result;
    u8 length = (u8)(len & WPAD_WRITE_LEN_MASK);
    cmd.command = WPAD_HIDREP_WRDATA;
    cmd.len = 21;
    cmd.callback = callback;
    memcpy(cmd.data, &addr, sizeof(addr));
    memcpy(cmd.data + 4, &length, sizeof(length));
    memcpy(cmd.data + 5, p_buf, len);

    result = __wpadPushCommand(queue, cmd);
    return result;
}

BOOL WPADiSendReadData(WPADCmdQueue* queue, void* p_buf, u16 len, u32 addr, WPADCallback callback) {
    WPADCommand cmd;
    BOOL result;


    cmd.command = WPAD_HIDREP_RDDATA;
    cmd.len = 6;
    cmd.callback = callback;

    memcpy(cmd.data, &addr, sizeof(addr));
    memcpy(cmd.data + 4, &len, sizeof(len));

    cmd.readBuf = p_buf;
    cmd.readLen = len;
    cmd.readAddr = addr;

    result = __wpadPushCommand(queue, cmd);
    return result;
}

BOOL WPADiIsAvailableCmdQueue(WPADCmdQueue* queue, s8 cmd_num) {
    s8 curr = __wpadGetQueueSize(queue);

    if (curr + cmd_num <= queue->cmdlen - 1) {
        return TRUE;
    } else {
        return FALSE;
    }
}

void WPADiClearQueue(WPADCmdQueue* queue) {
    BOOL enable;

    enable = OSDisableInterrupts();

    queue->head = 0;
    queue->tail = 0;
    memset(queue->cmd, 0, queue->cmdlen * sizeof(WPADCommand));

    OSRestoreInterrupts(enable);
}

BOOL WPADIsEnabledCallbackByKPAD(void) {
    return _wpadUsedCallback;
}

void WPADSetCallbackByKPAD(BOOL isKPAD) {
    _wpadUsedCallback = isKPAD;
}

static void __wpadCertFailed(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->certValidityStatus = -1;
    p_wpd->certWorkBusy = 0;
    p_wpd->certChallengeRandomBit = -1;
    p_wpd->certState = -1;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certWorkCounter = 0;
    p_wpd->certWorkMs = 0;
    memset(p_wpd->certLintX, 0, sizeof(p_wpd->certLintX));
    memset(p_wpd->certLintY, 0, sizeof(p_wpd->certLintY));
    memset(p_wpd->certLintBig, 0, sizeof(p_wpd->certLintBig));
    p_wpd->certLintBig[0] = 1;
    p_wpd->certLintY[0] = 1;
    p_wpd->certLintX[0] = 1;
    p_wpd->wmParamOffset = 0;
    p_wpd->certMayVerifyByCalibBlock = -1;
    p_wpd->devType = WPAD_DEV_NOT_SUPPORTED;

    if (p_wpd->extensionCallback) {
        p_wpd->extensionCallback(chan, WPAD_DEV_NOT_SUPPORTED);
    }
}

static void __wpadCertCalcModX(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u32 tmp[LINT_NUM_MAX_BUFSIZ];
    OSTick start = (OSTick)OSGetTime();
    s32 nMsb = LINTMsb((u32*)_wpadCertN.w);
    s32 msb;

    do {
        msb = LINTMsb(p_wpd->certLintBig);

        if (msb > nMsb) {
            LINTLshift(tmp, (u32*)_wpadCertN.w, msb - nMsb - 1);
            if (LINTCmp(p_wpd->certLintBig, tmp) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, tmp);
            }
        } else {
            if (LINTCmp(p_wpd->certLintBig, (u32*)_wpadCertN.w) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, (u32*)_wpadCertN.w);
            }
            memcpy(p_wpd->certLintX, p_wpd->certLintBig, sizeof(p_wpd->certLintX));
            p_wpd->certState = 9;
        }
    } while (OSTicksToMicroseconds((OSTick)OSGetTime() - start) < 80);

    p_wpd->certWorkBusy = 0;
    p_wpd->certStateWorkMs = 0;
}

static void __wpadCertCalcModY(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u32 tmp[LINT_NUM_MAX_BUFSIZ];
    OSTick start = (OSTick)OSGetTime();
    s32 nMsb = LINTMsb((u32*)_wpadCertN.w);
    s32 msb;

    do {
        msb = LINTMsb(p_wpd->certLintBig);

        if (msb > nMsb) {
            LINTLshift(tmp, (u32*)_wpadCertN.w, msb - nMsb - 1);
            if (LINTCmp(p_wpd->certLintBig, tmp) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, tmp);
            }
        } else {
            if (LINTCmp(p_wpd->certLintBig, (u32*)_wpadCertN.w) >= 0) {
                LINTSub(p_wpd->certLintBig, p_wpd->certLintBig, (u32*)_wpadCertN.w);
            }
            memcpy(p_wpd->certLintY, p_wpd->certLintBig, sizeof(p_wpd->certLintY));
            p_wpd->certState = 11;
        }
    } while (OSTicksToMicroseconds((OSTick)OSGetTime() - start) < 80);

    p_wpd->certWorkBusy = 0;
    p_wpd->certStateWorkMs = 0;
}

static void __wpadCertChallengeCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->certWorkBusy = 0;

    if (result == WPAD_ERR_OK) {
        p_wpd->certStateWorkMs = (s16)(p_wpd->certChallengeRandomBit == 0 ? 1000 : 9000);
        p_wpd->certState = 4;
    } else if (p_wpd->certWorkCounter++ != 0) {
        p_wpd->certStateWorkMs = 0;
        __wpadCertFailed(chan);
    }
}

static void __wpadCertProbeReadyCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->certWorkBusy = 0;

    if (result == WPAD_ERR_OK) {
        p_wpd->certStateWorkMs = 0;
        p_wpd->certWorkCounter++;

        if (p_wpd->certState == 0) {
            if (p_wpd->certProbeByte <= 4) {
                p_wpd->certWorkCounter = 0;
            }

            if (p_wpd->certProbeByte <= 12) {
                p_wpd->certStateWorkMs = 5500;
                p_wpd->certWorkCounter = 0;
            }

            if (p_wpd->certProbeByte == 14) {
                p_wpd->certState = 1;
                p_wpd->certWorkCounter = 0;
            }
        }

        if (p_wpd->certState == 4 && p_wpd->certProbeByte == 26) {
            p_wpd->certState = 5;
            p_wpd->certWorkCounter = 0;
        }
    } else {
        p_wpd->certStateWorkMs = 1000;
        p_wpd->certWorkCounter += 4;
    }

    if (p_wpd->certWorkCounter > 100) {
        __wpadCertFailed(chan);
    }
}

static void __wpadCertGetParamCallback(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u32 i;

    p_wpd->certWorkBusy = 0;

    if (result == WPAD_ERR_OK) {
        for (i = 0; i < p_wpd->wmReadLength / 4u; i++) {
            p_wpd->certParamPtr[i + p_wpd->wmParamOffset / 4u + 1] =
                (p_wpd->wmReadDataBuf[i * 4 + 0] << 0) | (p_wpd->wmReadDataBuf[i * 4 + 1] << 8) |
                (p_wpd->wmReadDataBuf[i * 4 + 2] << 16) | (p_wpd->wmReadDataBuf[i * 4 + 3] << 24);
        }

        p_wpd->certWorkCounter = 0;
        p_wpd->wmParamOffset += p_wpd->wmReadLength;

        if (p_wpd->wmParamOffset < WM_EXTENSION_CERT_PARAM_SIZE) {
            p_wpd->certStateWorkMs = 0;
        } else {
            for (i = 0; i < 16; i++) {
                if (p_wpd->certParamPtr[i + 1] != 0) {
                    p_wpd->certParamPtr[0] = i + 1;
                }
            }
        }
    } else if (p_wpd->certWorkCounter++ < 1) {
        p_wpd->certStateWorkMs = 0;
    } else {
        __wpadCertFailed(chan);
    }
}

static BOOL __wpadCertGetParam(s32 chan, u32* param) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (p_wpd->wmParamOffset < WM_EXTENSION_CERT_PARAM_SIZE) {
        p_wpd->certParamPtr = param;
        WPADiSendReadData(&p_wpd->extCmdQueue, p_wpd->wmReadDataBuf, WM_EXTENSION_CERT_PARAM_SIZE,
                          p_wpd->wmParamOffset + WM_REG_EXTENSION_CERT_PARAM, __wpadCertGetParamCallback);
        return FALSE;
    }

    p_wpd->certWorkBusy = 0;
    p_wpd->wmParamOffset = 0;
    return TRUE;
}

static void __wpadCertProbeReady(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    WPADiSendReadData(&p_wpd->extCmdQueue, &p_wpd->certProbeByte, 1, WM_REG_EXTENSION_CERT_PROBE,
                      __wpadCertProbeReadyCallback);
}

static void __wpadCertGetParamX(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (__wpadCertGetParam(chan, p_wpd->certLintX)) {
        if ((p_wpd->certLintX[0] > 1 || p_wpd->certLintX[1] > 1) &&
            LINTCmp(p_wpd->certLintX, (u32*)_wpadCertN.w) == -1) {
            p_wpd->certState = 2;
            p_wpd->certStateWorkMs = 500;
        } else {
            __wpadCertFailed(chan);
        }
    }
}

static void __wpadCertVerifyParamX(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (__wpadCertGetParam(chan, p_wpd->certLintBig)) {
        if ((p_wpd->certLintBig[0] > 1 || p_wpd->certLintBig[1] > 1) &&
            LINTCmp(p_wpd->certLintBig, (u32*)_wpadCertN.w) == -1 &&
            LINTCmp(p_wpd->certLintBig, p_wpd->certLintX) == 0) {
            memset(p_wpd->certLintBig, 0, sizeof(p_wpd->certLintBig));
            p_wpd->certLintBig[0] = 1;
            p_wpd->certChallengeRandomBit = (s8)(OSGetTick() & 1);
            p_wpd->certState = 3;
            p_wpd->certStateWorkMs = 0;
        } else {
            __wpadCertFailed(chan);
        }
    }
}

static void __wpadCertChallenge(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, (u8)p_wpd->certChallengeRandomBit, WM_REG_EXTENSION_CERT_CHALLENGE,
                          __wpadCertChallengeCallback);
}

static void __wpadCertGetParamY(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADLint n;

    if (__wpadCertGetParam(chan, p_wpd->certLintY)) {
        n = _wpadCertN;
        n.w[1]--;

        if ((p_wpd->certLintY[0] > 1 || p_wpd->certLintY[1] > 1) &&
            ((p_wpd->certChallengeRandomBit != 0 && LINTCmp(p_wpd->certLintY, (u32*)_wpadCertN.w) == -1) ||
             (p_wpd->certChallengeRandomBit == 0 && LINTCmp(p_wpd->certLintY, n.w) == -1))) {
            p_wpd->certStateWorkMs = 500;
            p_wpd->certState = 6;
        } else {
            __wpadCertFailed(chan);
        }
    }
}

static void __wpadCertVerifyParamY(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADLint n;

    if (__wpadCertGetParam(chan, p_wpd->certLintBig)) {
        n = _wpadCertN;
        n.w[1]--;

        if ((p_wpd->certLintBig[0] > 1 || p_wpd->certLintBig[1] > 1) &&
            ((p_wpd->certChallengeRandomBit != 0 && LINTCmp(p_wpd->certLintBig, (u32*)_wpadCertN.w) == -1) ||
             (p_wpd->certChallengeRandomBit == 0 && LINTCmp(p_wpd->certLintBig, n.w) == -1)) &&
            LINTCmp(p_wpd->certLintBig, p_wpd->certLintY) == 0) {
            memset(p_wpd->certLintBig, 0, sizeof(p_wpd->certLintBig));
            p_wpd->certLintBig[0] = 1;
            p_wpd->certState = 7;
            p_wpd->certStateWorkMs = 0;
        } else {
            __wpadCertFailed(chan);
        }
    }
}

static void __wpadCertCalcMulX(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (p_wpd->certChallengeRandomBit != 0) {
        LINTMul(p_wpd->certLintBig, p_wpd->certLintX, (u32*)_wpadCertV.w);
    } else {
        memcpy(p_wpd->certLintBig, p_wpd->certLintX, sizeof(p_wpd->certLintX));
    }

    p_wpd->certWorkBusy = 0;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = 8;
}

static void __wpadCertCalcMulY(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    LINTMul(p_wpd->certLintBig, p_wpd->certLintY, p_wpd->certLintY);
    p_wpd->certWorkBusy = 0;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = 10;
}

static void __wpadCertCompare(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    s32 cmp = LINTCmp(p_wpd->certLintX, p_wpd->certLintY);

    p_wpd->certWorkBusy = 0;
    p_wpd->certStateWorkMs = 0;
    p_wpd->certState = 12;

    if (cmp == 0) {
        p_wpd->certValidityStatus = 1;
        p_wpd->certMayVerifyByCalibBlock = 1;
    } else {
        __wpadCertFailed(chan);
    }
}

void __wpadCertWork(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if (p_wpd->certValidityStatus == 0 && p_wpd->certState >= 0 && p_wpd->info.attach) {
        if (!p_wpd->certWorkBusy) {
            if (p_wpd->certStateWorkMs-- < 0) {
                p_wpd->certWorkBusy = 1;

                switch (p_wpd->certState) {
                case 0:
                    __wpadCertProbeReady(chan);
                    break;
                case 1:
                    __wpadCertGetParamX(chan);
                    break;
                case 2:
                    __wpadCertVerifyParamX(chan);
                    break;
                case 3:
                    __wpadCertChallenge(chan);
                    break;
                case 4:
                    __wpadCertProbeReady(chan);
                    break;
                case 5:
                    __wpadCertGetParamY(chan);
                    break;
                case 6:
                    __wpadCertVerifyParamY(chan);
                    break;
                case 7:
                    __wpadCertCalcMulX(chan);
                    break;
                case 8:
                    __wpadCertCalcModX(chan);
                    break;
                case 9:
                    __wpadCertCalcMulY(chan);
                    break;
                case 10:
                    __wpadCertCalcModY(chan);
                    break;
                case 11:
                    __wpadCertCompare(chan);
                    break;
                }
            }
        }

        if (p_wpd->certWorkMs++ > 60000) {
            p_wpd->certState = 120;
            __wpadCertFailed(chan);
        }
    }
}

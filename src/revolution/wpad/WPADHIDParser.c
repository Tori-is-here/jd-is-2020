#include "__wpad.h"

#include "cmath"
#include "cstring"

/* OSNet.c */
u32 NETCalcCRC32(const void* data, u32 len);
/* WUD.c */
BOOL WUDiIsWBCEnabled(void);
extern int __OSInIPL;
/* WPAD.c */
BOOL WPADIsEnabledVSM(void);
BOOL WPADIsEnabledTRN(void);
BOOL WPADIsEnabledGTR(void);
BOOL WPADIsEnabledDRM(void);
BOOL WPADIsEnabledTKO(void);
BOOL WPADIsEnabledTBL(void);
BOOL WPADIsEnabledBLK(void);
BOOL WPADIsEnabledDRW(void);

typedef void (*WPADReportFunc)(u8 chan, u8* data, WPADStatus* status);

void __a1_20_status_report(u8 chan, u8* data, WPADStatus* status);
void __a1_21_user_data(u8 chan, u8* data, WPADStatus* status);
void __a1_22_ack(u8 chan, u8* data, WPADStatus* status);
void __a1_30_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_31_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_32_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_33_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_34_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_35_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_36_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_37_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_3d_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_3e_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_3f_data_type(u8 chan, u8* data, WPADStatus* status);
void __a1_unused_report(u8 chan, u8* data, WPADStatus* status);

#define HID_BUTTON_MASK 0x9F1F
#define FS_BUTTON_MASK  0x6000
#define TRIGGER_THRESHOLD 0x48

#define REFERENCE_X_RANGE 1332.5f
#define REFERENCE_Y_RANGE 1337.4f

static const u8 _invalidData[21] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
static const u8 _zeroData[21] = {0};

WPADReportFunc __a1_input_reports_array[] = {
    __a1_20_status_report, __a1_21_user_data,  __a1_22_ack,        __a1_unused_report,
    __a1_unused_report,    __a1_unused_report, __a1_unused_report, __a1_unused_report,
    __a1_unused_report,    __a1_unused_report, __a1_unused_report, __a1_unused_report,
    __a1_unused_report,    __a1_unused_report, __a1_unused_report, __a1_unused_report,
    __a1_30_data_type,     __a1_31_data_type,  __a1_32_data_type,  __a1_33_data_type,
    __a1_34_data_type,     __a1_35_data_type,  __a1_36_data_type,  __a1_37_data_type,
    __a1_unused_report,    __a1_unused_report, __a1_unused_report, __a1_unused_report,
    __a1_unused_report,    __a1_3d_data_type,  __a1_3e_data_type,  __a1_3f_data_type,
};

u8 _wpadDevType[WPAD_MAX_CONTROLLERS];
u8 _wpadDevMode[WPAD_MAX_CONTROLLERS];
u8 _wpadDevType2[WPAD_MAX_CONTROLLERS];
u8 _wpadDevType2Sub[WPAD_MAX_CONTROLLERS];
u8 _wpadCLCompt[WPAD_MAX_CONTROLLERS];
u8 _wpadExtInitRetryCnt[WPAD_MAX_CONTROLLERS];

// per-controller correction of the pointer coordinates, from the factory calibration
static f32 _dpdOffsetX[WPAD_MAX_CONTROLLERS] = {0.0f, 0.0f, 0.0f, 0.0f};
static f32 _dpdOffsetY[WPAD_MAX_CONTROLLERS] = {0.0f, 0.0f, 0.0f, 0.0f};
static f32 _dpdCenterX[WPAD_MAX_CONTROLLERS] = {0.0f, 0.0f, 0.0f, 0.0f};
static f32 _dpdCenterY[WPAD_MAX_CONTROLLERS] = {0.0f, 0.0f, 0.0f, 0.0f};
static f32 _dpdAngle[WPAD_MAX_CONTROLLERS] = {0.0f, 0.0f, 0.0f, 0.0f};

void __wpadAbortInitExtension(s32 chan, s32 result);
void __parse_ext_data(s32 chan, WPADStatus* status, u8 mode, u8* data, u8 len);

static void __wpadInitExtension(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    WPADiClearQueue(&p_wpd->extCmdQueue);
    WPADiSendSetReportType(&p_wpd->extCmdQueue, p_wpd->dataFormat, p_wpd->savePower, __wpadAbortInitExtension);
    p_wpd->extState = 1;

    if (p_wpd->isInitingMpls) {
        WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, 0, WM_REG_EXTENSION_FB, __wpadAbortInitExtension);
        WPADiSendReadData(&p_wpd->extCmdQueue, p_wpd->wmReadDataBuf, 16, WM_REG_EXTENSION_F0, __wpadAbortInitExtension);
    } else {
        WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, 0x55, WM_REG_EXTENSION_F0, __wpadAbortInitExtension);
        WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, 0, WM_REG_EXTENSION_FB, __wpadAbortInitExtension);
        WPADiSendReadData(&p_wpd->extCmdQueue, &p_wpd->wmReadDataBuf[10], 6, WM_REG_EXTENSION_FA,
                          __wpadAbortInitExtension);
    }

    p_wpd->isInitingMpls = 0;
}

void __wpadAbortInitExtension(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8 type;

    if (result != WPAD_ERR_OK) {
        WPADiClearQueue(&p_wpd->extCmdQueue);
        p_wpd->extState = 0;

        if (result == WPAD_ERR_NO_CONTROLLER) {
            type = WPAD_DEV_NONE;
        } else if (p_wpd->info.attach) {
            if (_wpadExtInitRetryCnt[chan]++ < 32) {
                __wpadInitExtension(chan);
                return;
            }
            type = WPAD_DEV_NOT_SUPPORTED;
        } else {
            WPADiSendSetReportType(&p_wpd->extCmdQueue, p_wpd->dataFormat, p_wpd->savePower, NULL);
            return;
        }

        p_wpd->devType = type;
        p_wpd->savedDevType = type;
        p_wpd->extWasDisconnected = 0;
        if (p_wpd->extensionCallback) {
            p_wpd->extensionCallback(chan, type);
        }
    }
}

void __wpadGetDevConfig(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[(int)chan];
    u8* p_buf = p_wpd->wmReadDataPtr;
    s16 refX[WPAD_DPD_MAX_OBJECTS] = {127, 896, 896, 127};
    s16 refY[WPAD_DPD_MAX_OBJECTS] = {93, 93, 674, 674};
    DPDObject obj[WPAD_DPD_MAX_OBJECTS];
    f32 x[WPAD_DPD_MAX_OBJECTS];
    f32 y[WPAD_DPD_MAX_OBJECTS];
    f32 angle[WPAD_DPD_MAX_OBJECTS];
    f32 refAngle[WPAD_DPD_MAX_OBJECTS];
    f32 diffX;
    f32 diffY;
    f32 avgY;
    f32 avgX;
    f32 angleY;
    f32 angleX;
    u8 checkSum;
    u8 i;
    int j;
    int index;

    p_wpd->devConf.obj[0].x = refX[0];
    p_wpd->devConf.obj[0].y = refY[0];
    p_wpd->devConf.obj[0].size = p_wpd->dpdDummyObjSize;
    p_wpd->devConf.obj[0].traceId = 0;
    p_wpd->devConf.obj[1].x = refX[1];
    p_wpd->devConf.obj[1].y = refY[1];
    p_wpd->devConf.obj[1].size = p_wpd->dpdDummyObjSize;
    p_wpd->devConf.obj[1].traceId = 1;
    p_wpd->devConf.obj[2].x = refX[2];
    p_wpd->devConf.obj[2].y = refY[2];
    p_wpd->devConf.obj[2].size = p_wpd->dpdDummyObjSize;
    p_wpd->devConf.obj[2].traceId = 2;
    p_wpd->devConf.obj[3].x = refX[3];
    p_wpd->devConf.obj[3].y = refY[3];
    p_wpd->devConf.obj[3].size = p_wpd->dpdDummyObjSize;
    p_wpd->devConf.obj[3].traceId = 3;
    p_wpd->devConf.acc_0g.x = 0x212;
    p_wpd->devConf.acc_0g.y = 0x212;
    p_wpd->devConf.acc_0g.z = 0x212;
    p_wpd->devConf.acc_1g.x = 0x27C;
    p_wpd->devConf.acc_1g.y = 0x27C;
    p_wpd->devConf.acc_1g.z = 0x27C;
    p_wpd->devConf.volume = 0;
    p_wpd->devConf.motor = 0;

    if (result != WPAD_ERR_OK) {
        return;
    }

    if (!p_wpd->oldFw) {
        for (i = 0; i < 2; i++) {
            index = i * 11;
            checkSum = 0;
            for (j = index; j < index + 10; j++) {
                checkSum += p_buf[j];
            }
            checkSum = (u8)(checkSum + 0x55);

            if (checkSum == p_buf[index + 10]) {
                obj[0].x = (s16)((s16)((u16)p_buf[index + 0] & 0xFF) | (u16)((u16)(p_buf[index + 2] & 0x30) << 4));
                obj[0].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 -
                                 (s16)((s16)((u16)p_buf[index + 1] & 0xFF) | (u16)((u16)(p_buf[index + 2] & 0xC0) << 2)));
                obj[0].size = p_wpd->dpdDummyObjSize;
                obj[0].traceId = 0;
                obj[1].x = (s16)((s16)((u16)p_buf[index + 3] & 0xFF) | (u16)((u16)(p_buf[index + 2] & 0x03) << 8));
                obj[1].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 -
                                 (s16)((s16)((u16)p_buf[index + 4] & 0xFF) | (u16)((u16)(p_buf[index + 2] & 0x0C) << 6)));
                obj[1].size = p_wpd->dpdDummyObjSize;
                obj[1].traceId = 1;
                obj[2].x = (s16)((s16)((u16)p_buf[index + 5] & 0xFF) | (u16)((u16)(p_buf[index + 7] & 0x30) << 4));
                obj[2].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 -
                                 (s16)((s16)((u16)p_buf[index + 6] & 0xFF) | (u16)((u16)(p_buf[index + 7] & 0xC0) << 2)));
                obj[2].size = p_wpd->dpdDummyObjSize;
                obj[2].traceId = 2;
                obj[3].x = (s16)((s16)((u16)p_buf[index + 8] & 0xFF) | (u16)((u16)(p_buf[index + 7] & 0x03) << 8));
                obj[3].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 -
                                 (s16)((s16)((u16)p_buf[index + 9] & 0xFF) | (u16)((u16)(p_buf[index + 7] & 0x0C) << 6)));
                obj[3].size = p_wpd->dpdDummyObjSize;
                obj[3].traceId = 3;

                for (j = 0; j < WPAD_DPD_MAX_OBJECTS; j++) {
                    if (obj[j].x < 512 && obj[j].y < 384) {
                        p_wpd->devConf.obj[0].x = obj[j].x;
                        p_wpd->devConf.obj[0].y = obj[j].y;
                        p_wpd->devConf.obj[0].size = obj[j].size;
                        p_wpd->devConf.obj[0].traceId = obj[j].traceId;
                    }
                    if (obj[j].x > 512 && obj[j].y < 384) {
                        p_wpd->devConf.obj[1].x = obj[j].x;
                        p_wpd->devConf.obj[1].y = obj[j].y;
                        p_wpd->devConf.obj[1].size = obj[j].size;
                        p_wpd->devConf.obj[1].traceId = obj[j].traceId;
                    }
                    if (obj[j].x > 512 && obj[j].y > 384) {
                        p_wpd->devConf.obj[2].x = obj[j].x;
                        p_wpd->devConf.obj[2].y = obj[j].y;
                        p_wpd->devConf.obj[2].size = obj[j].size;
                        p_wpd->devConf.obj[2].traceId = obj[j].traceId;
                    }
                    if (obj[j].x < 512 && obj[j].y > 384) {
                        p_wpd->devConf.obj[3].x = obj[j].x;
                        p_wpd->devConf.obj[3].y = obj[j].y;
                        p_wpd->devConf.obj[3].size = obj[j].size;
                        p_wpd->devConf.obj[3].traceId = obj[j].traceId;
                    }
                }
                break;
            }
        }
    }

    diffY = 0.0f;
    diffX = 0.0f;
    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; i++) {
        x[i] = p_wpd->devConf.obj[i].x;
        y[i] = p_wpd->devConf.obj[i].y;
        diffX += p_wpd->devConf.obj[i].x - refX[i];
        diffY += p_wpd->devConf.obj[i].y - refY[i];
    }

    avgX = diffX / 4.0f;
    avgY = diffY / 4.0f;

    angleX = (f32)atan((126.5f + avgX) / REFERENCE_X_RANGE) - (f32)atan(126.5f / REFERENCE_X_RANGE);
    angleY = (f32)atan((93.0f + avgY) / REFERENCE_Y_RANGE) - (f32)atan(93.0f / REFERENCE_Y_RANGE);
    _dpdOffsetX[chan] = REFERENCE_X_RANGE * (-1.0f * (f32)tan(angleX));
    _dpdOffsetY[chan] = REFERENCE_Y_RANGE * (-1.0f * (f32)tan(angleY));

    _dpdCenterY[chan] = 0.0f;
    _dpdCenterX[chan] = 0.0f;
    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; i++) {
        x[i] += _dpdOffsetX[chan];
        y[i] += _dpdOffsetY[chan];
        _dpdCenterX[chan] += x[i];
        _dpdCenterY[chan] += y[i];
    }
    _dpdCenterX[chan] *= 0.25f;
    _dpdCenterY[chan] *= 0.25f;

    _dpdAngle[chan] = 0.0f;
    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; i++) {
        angle[i] = atan((y[i] - _dpdCenterY[chan]) / (x[i] - _dpdCenterX[chan]));
        refAngle[i] = atan((refY[i] - 383.5f) / (refX[i] - 511.5f));
        _dpdAngle[chan] += angle[i] - refAngle[i];
    }
    _dpdAngle[(int)chan] *= 0.25f;

    for (i = 0; i < 2; i++) {
        checkSum = 0;
        index = i * 10;
        if (!p_wpd->oldFw) {
            index += 22;
        }

        for (j = index; j < index + 9; j++) {
            checkSum += p_buf[j];
        }
        checkSum = (u8)(checkSum + 0x55);

        if (checkSum == p_buf[index + 9]) {
            p_wpd->devConf.acc_0g.x = (s16)((u16)(((u16)p_buf[index + 0] << 2) & 0xFFFC) | (u16)((u16)(p_buf[index + 3] >> 4) & 3));
            p_wpd->devConf.acc_0g.y = (s16)((u16)(((u16)p_buf[index + 1] << 2) & 0xFFFC) | (u16)((u16)(p_buf[index + 3] >> 2) & 3));
            p_wpd->devConf.acc_0g.z = (s16)((u16)(((u16)p_buf[index + 2] << 2) & 0xFFFC) | (u16)((u16)p_buf[index + 3] & 3));
            p_wpd->devConf.acc_1g.x = (s16)((u16)(((u16)p_buf[index + 4] << 2) & 0xFFFC) | (u16)((u16)(p_buf[index + 7] >> 4) & 3));
            p_wpd->devConf.acc_1g.y = (s16)((u16)(((u16)p_buf[index + 5] << 2) & 0xFFFC) | (u16)((u16)(p_buf[index + 7] >> 2) & 3));
            p_wpd->devConf.acc_1g.z = (s16)((u16)(((u16)p_buf[index + 6] << 2) & 0xFFFC) | (u16)((u16)p_buf[index + 7] & 3));
            p_wpd->devConf.volume = (u8)(p_buf[index + 8] & 0x7F);
            p_wpd->devConf.motor = (u8)(p_buf[index + 8] & 0x80);
            break;
        }
    }
}

#pragma dont_inline on
BOOL __wpadCheckCalibration(u8* p_buf, u8 len, BOOL crc) {
    BOOL result = FALSE;
    u8 sum = 0;
    u8 i;

    if (!crc) {
        for (i = 0; i < len; i++) {
            sum += p_buf[i];
        }

        if ((u8)(sum + 0x55) == p_buf[len] && (u8)(sum + 0xAA) == p_buf[len + 1]) {
            result = TRUE;
        }
    } else {
        u32 crcValue = NETCalcCRC32(p_buf, len);

        if (crcValue == *(u32*)(p_buf + len)) {
            result = TRUE;
        }
    }

    return result;
}

#pragma dont_inline reset

static void __wpadGetFsConfig(s32 chan, u8* p_buf) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->extConf.fs.acc_0g.x = (s16)((u16)(((u16)p_buf[0] << 2) & 0xFFFC) | (u16)((u16)(p_buf[3] >> 4) & 3));
    p_wpd->extConf.fs.acc_0g.y = (s16)((u16)(((u16)p_buf[1] << 2) & 0xFFFC) | (u16)((u16)(p_buf[3] >> 2) & 3));
    p_wpd->extConf.fs.acc_0g.z = (s16)((u16)(((u16)p_buf[2] << 2) & 0xFFFC) | (u16)((u16)p_buf[3] & 3));
    p_wpd->extConf.fs.acc_1g.x = (s16)((u16)(((u16)p_buf[4] << 2) & 0xFFFC) | (u16)((u16)(p_buf[7] >> 4) & 3));
    p_wpd->extConf.fs.acc_1g.y = (s16)((u16)(((u16)p_buf[5] << 2) & 0xFFFC) | (u16)((u16)(p_buf[7] >> 2) & 3));
    p_wpd->extConf.fs.acc_1g.z = (s16)((u16)(((u16)p_buf[6] << 2) & 0xFFFC) | (u16)((u16)p_buf[7] & 3));
    p_wpd->extConf.fs.stick.x_max = (s8)p_buf[8];
    p_wpd->extConf.fs.stick.x_min = (s8)p_buf[9];
    p_wpd->extConf.fs.stick.y_max = (s8)p_buf[11];
    p_wpd->extConf.fs.stick.y_min = (s8)p_buf[12];

    if (!p_wpd->calibrated) {
        p_wpd->extConf.fs.stick.x = (s8)p_buf[10];
        p_wpd->extConf.fs.stick.y = (s8)p_buf[13];
    }
}

void __wpadGetClConfig(s32 chan, u8* p_buf) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->extConf.cl.lstk.x_max = (s8)p_buf[0];
    p_wpd->extConf.cl.lstk.x_min = (s8)p_buf[1];
    p_wpd->extConf.cl.lstk.y_max = (s8)p_buf[3];
    p_wpd->extConf.cl.lstk.y_min = (s8)p_buf[4];
    p_wpd->extConf.cl.rstk.x_max = (s8)p_buf[6];
    p_wpd->extConf.cl.rstk.x_min = (s8)p_buf[7];
    p_wpd->extConf.cl.rstk.y_max = (s8)p_buf[9];
    p_wpd->extConf.cl.rstk.y_min = (s8)p_buf[10];

    if (!p_wpd->calibrated) {
        p_wpd->extConf.cl.lstk.x = (s8)p_buf[2];
        p_wpd->extConf.cl.lstk.y = (s8)p_buf[5];
        p_wpd->extConf.cl.rstk.x = (s8)p_buf[8];
        p_wpd->extConf.cl.rstk.y = (s8)p_buf[11];
        p_wpd->extConf.cl.triggerL = p_buf[12];
        p_wpd->extConf.cl.triggerR = p_buf[13];
    }
}

static void __wpadGetMplsHighConfig(int chan, u8* p_buf) {
    WPADMplsCalibration* p_mpls = &_wpdcb[chan]->extConf.mpls.high;

    p_mpls->pitchZero = 5000.0f + (f32)((p_buf[4] << 8) | p_buf[5]) / 10.0f;
    p_mpls->yawZero = 5000.0f + (f32)((p_buf[0] << 8) | p_buf[1]) / 10.0f;
    p_mpls->rollZero = 5000.0f + (f32)((p_buf[2] << 8) | p_buf[3]) / 10.0f;
    p_mpls->degrees = p_buf[12] * 6;
    if (p_mpls->degrees == 0) {
        p_mpls->degrees = 91;
    }
    p_mpls->pitchScale = (f32)((s16)((u16)(p_buf[10] << 8) & 0xFF00) | (s16)((s16)p_buf[11] & 0xFF)) / 10.0f;
    p_mpls->yawScale = (f32)((s16)((u16)(p_buf[6] << 8) & 0xFF00) | (s16)((s16)p_buf[7] & 0xFF)) / 10.0f;
    p_mpls->rollScale = (f32)((s16)((u16)(p_buf[8] << 8) & 0xFF00) | (s16)((s16)p_buf[9] & 0xFF)) / 10.0f;
    p_mpls->pitchScale = p_mpls->pitchScale < 0.0f ? p_mpls->pitchScale - 4000.0f : 4000.0f + p_mpls->pitchScale;
    p_mpls->yawScale = p_mpls->yawScale < 0.0f ? p_mpls->yawScale - 4000.0f : 4000.0f + p_mpls->yawScale;
    p_mpls->rollScale = p_mpls->rollScale < 0.0f ? p_mpls->rollScale - 4000.0f : 4000.0f + p_mpls->rollScale;
}

static void __wpadGetMplsLowConfig(int chan, u8* p_buf) {
    WPADMplsCalibration* p_mpls = &_wpdcb[chan]->extConf.mpls.low;

    p_mpls->pitchZero = 5000.0f + (f32)((p_buf[18] << 8) | p_buf[19]) / 10.0f;
    p_mpls->yawZero = 5000.0f + (f32)((p_buf[14] << 8) | p_buf[15]) / 10.0f;
    p_mpls->rollZero = 5000.0f + (f32)((p_buf[16] << 8) | p_buf[17]) / 10.0f;
    p_mpls->degrees = p_buf[26] * 6;
    if (p_mpls->degrees == 0) {
        p_mpls->degrees = 91;
    }
    p_mpls->pitchScale = (f32)((s16)((u16)(p_buf[24] << 8) & 0xFF00) | (s16)((s16)p_buf[25] & 0xFF)) / 10.0f;
    p_mpls->yawScale = (f32)((s16)((u16)(p_buf[20] << 8) & 0xFF00) | (s16)((s16)p_buf[21] & 0xFF)) / 10.0f;
    p_mpls->rollScale = (f32)((s16)((u16)(p_buf[22] << 8) & 0xFF00) | (s16)((s16)p_buf[23] & 0xFF)) / 10.0f;
    p_mpls->pitchScale = p_mpls->pitchScale < 0.0f ? p_mpls->pitchScale - 4000.0f : 4000.0f + p_mpls->pitchScale;
    p_mpls->yawScale = p_mpls->yawScale < 0.0f ? p_mpls->yawScale - 4000.0f : 4000.0f + p_mpls->yawScale;
    p_mpls->rollScale = p_mpls->rollScale < 0.0f ? p_mpls->rollScale - 4000.0f : 4000.0f + p_mpls->rollScale;
}


static void __wpadSetDefaultFsConfig(WPADControlBlock* p_wpd) {
    p_wpd->extConf.fs.acc_0g.x = p_wpd->extConf.fs.acc_0g.y = p_wpd->extConf.fs.acc_0g.z = 0x200;
    p_wpd->extConf.fs.acc_1g.x = p_wpd->extConf.fs.acc_1g.y = p_wpd->extConf.fs.acc_1g.z = 0x2CC;
}

void __wpadGetExtConfig(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8* p_buf = p_wpd->wmReadDataPtr;
    u8 id0;
    u8 id1;

    if (!p_wpd->info.attach) {
        _wpadDevType[chan] = WPAD_DEV_CORE;
        p_wpd->devType = WPAD_DEV_CORE;
        _wpadDevMode[chan] = 0;
        p_wpd->devMode = 0;
        return;
    }

    switch (result) {
    case WPAD_ERR_NO_CONTROLLER:
        p_wpd->devType = WPAD_DEV_NONE;
        p_wpd->savedDevType = WPAD_DEV_NONE;
        p_wpd->extWasDisconnected = 0;
        break;
    case WPAD_ERR_OK:
        p_wpd->devType = _wpadDevType[chan];
        break;
    default:
        p_wpd->devType = WPAD_DEV_NOT_SUPPORTED;
        p_wpd->savedDevType = WPAD_DEV_NOT_SUPPORTED;
        p_wpd->extWasDisconnected = 0;
        break;
    }
    p_wpd->devMode = _wpadDevMode[chan];

    if (p_wpd->devType == WPAD_DEV_FS) {
        __wpadSetDefaultFsConfig(p_wpd);
        if (__wpadCheckCalibration(p_buf, 14, FALSE)) {
            __wpadGetFsConfig(chan, p_buf);
        } else if (__wpadCheckCalibration(p_buf + 16, 14, FALSE)) {
            __wpadGetFsConfig(chan, p_buf + 16);
        }
    } else if (p_wpd->devType == WPAD_DEV_CLASSIC) {
        if (__wpadCheckCalibration(p_buf, 14, FALSE)) {
            __wpadGetClConfig(chan, p_buf);
        } else {
            __wpadGetClConfig(chan, p_buf + 16);
        }
    } else if (p_wpd->devType == WPAD_DEV_MOTION_PLUS ||
        p_wpd->devType == WPAD_DEV_MPLS_PT_FS ||
        p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC ||
        p_wpd->devType == WPAD_DEV_MPLS_PT_FUTURE) {
        p_wpd->noParseMplsCount = 5;

        p_wpd->extConf.mpls.high.pitchZero = p_wpd->extConf.mpls.high.yawZero = p_wpd->extConf.mpls.high.rollZero = 8192.0f;
        p_wpd->extConf.mpls.high.pitchScale = p_wpd->extConf.mpls.high.yawScale = p_wpd->extConf.mpls.high.rollScale = 5333.0f;
        p_wpd->extConf.mpls.high.degrees = 1200;
        p_wpd->extConf.mpls.low.pitchZero = p_wpd->extConf.mpls.low.yawZero = p_wpd->extConf.mpls.low.rollZero = 8192.0f;
        p_wpd->extConf.mpls.low.pitchScale = p_wpd->extConf.mpls.low.yawScale = p_wpd->extConf.mpls.low.rollScale = 5400.0f;
        p_wpd->extConf.mpls.low.degrees = 270;
        p_wpd->extConf.mpls.calibID = 0xFFFF;
        p_wpd->extConf.mpls.calibCRC = 0xFFFFFFFF;

        // move the checksum in the middle of the block to its end
        id0 = p_buf[14];
        id1 = p_buf[15];
        memcpy(&p_buf[14], &p_buf[16], 14);
        p_buf[28] = id0;
        p_buf[29] = id1;

        if (__wpadCheckCalibration(p_buf, 28, TRUE)) {
            __wpadGetMplsHighConfig(chan, p_buf);
            __wpadGetMplsLowConfig(chan, p_buf);
            p_wpd->extConf.mpls.calibID = (u16)((p_buf[13] << 8) | p_buf[27]);
            p_wpd->extConf.mpls.calibCRC = NETCalcCRC32(p_buf, 28);
        }

        p_wpd->certState = 0;
        if (p_wpd->lastMplsCalibID == p_wpd->extConf.mpls.calibID && p_wpd->lastMplsCalibCRC == p_wpd->extConf.mpls.calibCRC) {
            if (p_wpd->certMayVerifyByCalibBlock == 1) {
                p_wpd->certValidityStatus = 1;
                p_wpd->certState = 12;
            }
        } else {
            p_wpd->certMayVerifyByCalibBlock = 0;
        }

        if (p_wpd->certMayVerifyByCalibBlock != 1 && p_wpd->certProbeStartingValue >= 14) {
            _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
            p_wpd->devType = WPAD_DEV_NOT_SUPPORTED;
        }

        p_wpd->lastMplsCalibID = p_wpd->extConf.mpls.calibID;
        p_wpd->lastMplsCalibCRC = p_wpd->extConf.mpls.calibCRC;
    } else if (p_wpd->devType == WPAD_DEV_BALANCE_CHECKER) {
        if (p_wpd->wmReadLength == 1) {
            return;
        }
    } else if (p_wpd->devType == WPAD_DEV_VSM) {
        if (p_wpd->wmReadLength != 32) {
            return;
        }
    }

    if (p_wpd->extensionCallback) {
        p_wpd->extensionCallback(chan, p_wpd->devType);
    }
    p_wpd->cmdBlkCallback = NULL;
}

void __wpadGetExtConfig2(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8* p_buf = p_wpd->wmReadDataPtr;

    if (!p_wpd->hasReadExtType2) {
        return;
    }

    if (result == WPAD_ERR_OK) {
        if (_wpadDevType2[chan] == 0) {
            __wpadSetDefaultFsConfig(p_wpd);
            if (__wpadCheckCalibration(p_buf, 14, FALSE)) {
                __wpadGetFsConfig(chan, p_buf);
                p_wpd->parseMPState = 4;
            } else if (p_wpd->parseMPState == 3) {
                p_wpd->parseMPState += 3;
            } else {
                p_wpd->parseMPState = 4;
            }
        } else {
            p_wpd->parseMPState = 4;
        }
    } else if (result == WPAD_ERR_TRANSFER) {
        p_wpd->parseMPState = 2;
    }
}

#pragma dont_inline on
BOOL __wpadIsExtEncryptMain(u8 type) {
    if (type == WPAD_DEV_FS || type == WPAD_DEV_CLASSIC || type == WPAD_DEV_BALANCE_CHECKER || type == WPAD_DEV_VSM ||
        type == WPAD_DEV_GUITAR || type == WPAD_DEV_DRUM || type == WPAD_DEV_TURNTABLE ||
        (type >= WPAD_DEV_BULK_1 && type <= WPAD_DEV_BULK_8)) {
        return TRUE;
    }

    return FALSE;
}

#pragma dont_inline reset

static inline void __wpadInitCert(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->certValidityStatus = 0;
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
}

void __wpadGetExtType(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADCmdQueue* queue = &p_wpd->extCmdQueue;
    u8* p_buf = p_wpd->wmReadDataBuf;

    if (result == WPAD_ERR_OK) {
        if (!p_wpd->info.attach) {
            _wpadDevType[chan] = WPAD_DEV_CORE;
            p_wpd->devType = WPAD_DEV_CORE;
            _wpadDevMode[chan] = 0;
            p_wpd->devMode = 0;
            return;
        }

        if (memcmp(p_buf, _invalidData, 16) == 0 || (p_buf[12] == 0 && p_buf[13] == 0)) {
            _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
            _wpadDevMode[chan] = 0;
        } else {
            _wpadCLCompt[chan] = 0;
            _wpadDevMode[chan] = p_buf[14];

            switch (p_buf[15]) {
            case 0:
                _wpadDevType[chan] = WPAD_DEV_FS;
                break;
            case 1:
                _wpadDevType[chan] = WPAD_DEV_CLASSIC;
                break;
            case 2:
                _wpadDevType[chan] = WUDiIsWBCEnabled() ? WPAD_DEV_BALANCE_CHECKER : WPAD_DEV_FUTURE;
                break;
            case 16:
                _wpadDevType[chan] = WPADIsEnabledTRN() ? WPAD_DEV_TRAIN : WPAD_DEV_FUTURE;
                break;
            case 17:
                _wpadDevType[chan] = WPADIsEnabledTKO() ? WPAD_DEV_TAIKO : WPAD_DEV_FUTURE;
                break;
            case 18:
                _wpadDevType[chan] = WPADIsEnabledDRW() ? WPAD_DEV_DRAWING : WPAD_DEV_FUTURE;
                break;
            case 3:
                if (__OSInIPL) {
                    _wpadDevType[chan] = WPAD_DEV_CLASSIC;
                    _wpadDevMode[chan] = 1;
                    _wpadCLCompt[chan] = 1;
                } else {
                    switch (p_buf[10]) {
                    case 0:
                        _wpadDevType[chan] = WPADIsEnabledGTR() ? WPAD_DEV_GUITAR : WPAD_DEV_FUTURE;
                        break;
                    case 1:
                        _wpadDevType[chan] = WPADIsEnabledDRM() ? WPAD_DEV_DRUM : WPAD_DEV_FUTURE;
                        break;
                    case 3:
                        _wpadDevType[chan] = WPADIsEnabledTBL() ? WPAD_DEV_TURNTABLE : WPAD_DEV_FUTURE;
                        break;
                    case 4:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_1 : WPAD_DEV_FUTURE;
                        break;
                    case 5:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_2 : WPAD_DEV_FUTURE;
                        break;
                    case 6:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_3 : WPAD_DEV_FUTURE;
                        break;
                    case 7:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_4 : WPAD_DEV_FUTURE;
                        break;
                    case 8:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_5 : WPAD_DEV_FUTURE;
                        break;
                    case 9:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_6 : WPAD_DEV_FUTURE;
                        break;
                    case 10:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_7 : WPAD_DEV_FUTURE;
                        break;
                    case 11:
                        _wpadDevType[chan] = WPADIsEnabledBLK() ? WPAD_DEV_BULK_8 : WPAD_DEV_FUTURE;
                        break;
                    default:
                        _wpadDevType[chan] = WPAD_DEV_FUTURE;
                        break;
                    }
                }
                break;
            case 4:
                if (WPADIsEnabledVSM()) {
                    _wpadDevType[chan] = WPAD_DEV_VSM;
                    p_wpd->currPwmDuty = 0;
                } else {
                    _wpadDevType[chan] = WPAD_DEV_FUTURE;
                }
                break;
            case 5:
                switch (p_buf[14]) {
                case 4:
                case 5:
                case 7:
                    _wpadDevType[chan] = WPAD_DEV_MOTION_PLUS;
                    break;
                default:
                    _wpadDevType[chan] = WPAD_DEV_FUTURE;
                    break;
                }
                p_wpd->hasReadExtType2 = 0;
                p_wpd->parseMPState = 0;
                p_wpd->at_0x93c = WPAD_DEV_NONE;
                _wpadDevType2[chan] = p_buf[9];
                _wpadDevType2Sub[chan] = p_buf[8];
                p_wpd->mplsUptimeMs = 0;
                break;
            default:
                _wpadDevType[chan] = WPAD_DEV_FUTURE;
                break;
            }
        }

        if (_wpadDevType[chan] == WPAD_DEV_CLASSIC) {
            if (_wpadDevMode[chan] < 1 || _wpadDevMode[chan] > 3) {
                _wpadDevType[chan] = WPAD_DEV_NOT_SUPPORTED;
            }
        }

        if (p_wpd->extWasDisconnected && p_wpd->savedDevType == _wpadDevType[chan]) {
            if (p_wpd->calibrated) {
                p_wpd->calibrated = 1;
            }
        } else {
            p_wpd->calibrated = 0;
        }
        p_wpd->savedDevType = _wpadDevType[chan];
        p_wpd->extWasDisconnected = 0;

        if (_wpadDevType[chan] == WPAD_DEV_FUTURE ||
            _wpadDevType[chan] == WPAD_DEV_NOT_SUPPORTED) {
            p_wpd->devType = _wpadDevType[chan];
            p_wpd->devMode = _wpadDevMode[chan];
            if (p_wpd->extensionCallback) {
                p_wpd->extensionCallback(chan, p_wpd->devType);
            }
            return;
        } else if (_wpadDevType[chan] == WPAD_DEV_MOTION_PLUS ||
            _wpadDevType[chan] == WPAD_DEV_MPLS_PT_FS ||
            _wpadDevType[chan] == WPAD_DEV_MPLS_PT_CLASSIC ||
            _wpadDevType[chan] == WPAD_DEV_MPLS_PT_FUTURE) {
            __wpadInitCert(chan);
            p_wpd->certProbeStartingValue = p_buf[7];
        } else {
            if (__wpadIsExtEncryptMain(_wpadDevType[chan])) {
                p_wpd->extState = 2;
                WPADiCreateKey(chan);
            } else {
                p_wpd->extState = 3;
                WPADiCreateKeyFor3rd(chan);
            }

            WPADiSendWriteDataCmd(queue, 0xAA, WM_REG_EXTENSION_F0, __wpadAbortInitExtension);
            WPADiSendWriteData(queue, &p_wpd->key[0], 6, WM_REG_EXTENSION_40, __wpadAbortInitExtension);
            WPADiSendWriteData(queue, &p_wpd->key[6], 6, WM_REG_EXTENSION_46, __wpadAbortInitExtension);
            WPADiSendWriteData(queue, &p_wpd->key[12], 4, WM_REG_EXTENSION_4C, __wpadAbortInitExtension);

            if (_wpadDevType[chan] == WPAD_DEV_BALANCE_CHECKER) {
                WPADiSendWriteDataCmd(queue, 0xAA, WM_REG_EXTENSION_CERT_CHALLENGE, __wpadAbortInitExtension);
                WPADiSendWriteDataCmd(queue, 0xAA, WM_REG_EXTENSION_CERT_CHALLENGE, __wpadAbortInitExtension);
                WPADiSendWriteDataCmd(queue, 0xAA, WM_REG_EXTENSION_CERT_CHALLENGE, __wpadAbortInitExtension);
            }
        }

        WPADiSendReadData(queue, p_wpd->wmReadDataBuf, WM_EXTENSION_CONFIG_SIZE, WM_REG_EXTENSION_CONFIG,
                          p_wpd->extensionCallback);
    } else {
        p_wpd->devType = WPAD_DEV_NOT_SUPPORTED;
        p_wpd->devMode = 0;
        p_wpd->savedDevType = WPAD_DEV_NOT_SUPPORTED;
        p_wpd->extWasDisconnected = 0;
    }
}

static void __wpadGetExtType2(s32 chan, s32 result) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8* p_buf = p_wpd->wmReadDataPtr;

    if (p_wpd->hasReadExtType2 && p_wpd->parseMPState == 1) {
        if (result != WPAD_ERR_OK) {
            p_wpd->parseMPState = 0;
        } else {
            p_wpd->parseMPState = 2;
            p_wpd->calibrated = 0;
            _wpadDevType2[chan] = p_buf[3];
            _wpadDevType2Sub[chan] = p_buf[2];
        }
    }
}

void __wpadGetGameInfo(s32 chan, s32 result, u8 index) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADMEMGameInfo* p_info = p_wpd->wmReadDataPtr;
    u8* p_buf = p_wpd->wmReadDataPtr;
    int i;
    u8 sum = 0;

    if (result == WPAD_ERR_OK) {
        for (i = 0; i < 47; i++) {
            sum += p_buf[i];
        }

        if (p_info->checkSum == (u8)(sum + 0x55)) {
            memcpy(&p_wpd->gameInfo, p_buf, sizeof(WPADMEMGameInfo));
            p_wpd->gameInfoErr[index] = WPAD_ERR_OK;
        } else {
            p_wpd->gameInfoErr[index] = WPAD_ERR_INVALID;
        }
    } else {
        p_wpd->gameInfoErr[index] = WPAD_ERR_INVALID;
    }
}

void __wpadCheckDataFormat(u8 chan, u8 report, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    if ((report == RPTID_DATA_BTN && p_wpd->dataFormat == WPAD_FMT_CORE_BTN) ||
        (report == RPTID_DATA_BTN_ACC && p_wpd->dataFormat == WPAD_FMT_CORE_BTN_ACC) ||
        (report == RPTID_DATA_BTN_EXT8 &&
         (p_wpd->dataFormat == WPAD_FMT_FS_BTN || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN ||
          p_wpd->dataFormat == WPAD_FMT_TRAIN)) ||
        (report == RPTID_DATA_BTN_ACC_DPD12 && p_wpd->dataFormat == WPAD_FMT_CORE_BTN_ACC_DPD) ||
        (report == RPTID_DATA_BTN_EXT19 && p_wpd->dataFormat == WPAD_FMT_BALANCE_CHECKER) ||
        (report == RPTID_DATA_BTN_ACC_EXT16 &&
         (p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC ||
          p_wpd->dataFormat == WPAD_FMT_VSM || p_wpd->dataFormat == WPAD_FMT_UNK_20 ||
          p_wpd->dataFormat == WPAD_FMT_BULK)) ||
        (report == RPTID_DATA_BTN_ACC_DPD10_EXT9 &&
         (p_wpd->dataFormat == WPAD_FMT_FS_BTN_ACC_DPD || p_wpd->dataFormat == WPAD_FMT_CLASSIC_BTN_ACC_DPD ||
          p_wpd->dataFormat == WPAD_FMT_GUITAR || p_wpd->dataFormat == WPAD_FMT_DRUM ||
          p_wpd->dataFormat == WPAD_FMT_MOTION_PLUS || p_wpd->dataFormat == WPAD_FMT_TAIKO ||
          p_wpd->dataFormat == WPAD_FMT_TURNTABLE)) ||
        (report == RPTID_DATA_BTN_ACC_DPD18_1 && p_wpd->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED) ||
        (report == RPTID_DATA_BTN_ACC_DPD18_2 && p_wpd->dataFormat == WPAD_FMT_BTN_ACC_DPD_EXTENDED)) {
        status->err = WPAD_ERR_OK;
    } else {
        status->err = WPAD_ERR_INVALID;
    }
}

s32 WPADiHIDParser(u8 chan, u8* data) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    s32 result = 0;
    WPADStatus* status;

    if (data[0] >= 0x20 && data[0] <= 0x3F) {
        enable = OSDisableInterrupts();
        status = (WPADStatus*)&_wpdcb[chan]->rxBufs[_wpdcb[chan]->rxBufIndex];

        if (data[0] != RPTID_DATA_BTN_ACC_DPD18_1 && data[0] != RPTID_DATA_BTN_ACC_DPD18_2) {
            memset(status, 0, WPAD_RX_DATASIZE);
        }

        __wpadCheckDataFormat(chan, data[0], status);
        __a1_input_reports_array[data[0] - 0x20](chan, data, status);

        if (!p_wpd->handshakeFinished) {
            status->err = WPAD_ERR_INVALID;
        }
        status->dev = p_wpd->devType;

        if (data[0] != RPTID_DATA_BTN_ACC_DPD18_1 && data[0] != RPTID_DATA_BTN_ACC_DPD18_2) {
            _wpdcb[chan]->rxBufIndex = (u8)(_wpdcb[chan]->rxBufIndex ? 0 : 1);
        }

        OSRestoreInterrupts(enable);
        WPADiExcludeButton(chan);
        WPADiCopyOut(chan);
    } else {
        result = -1;
    }

    return result;
}

static void __wpadCopyLastStatus(u8 chan, WPADStatus* status) {
    memcpy(status, &_wpdcb[chan]->rxBufs[_wpdcb[chan]->rxBufIndex == 0], WPAD_RX_DATASIZE);
}

static void __parse_button_keep_ext(u8* data, WPADStatus* status) {
    status->button = (u16)((status->button & FS_BUTTON_MASK) | ((u16)((u16)((u16)data[1] & 0xFF) | (u16)((u16)(data[2] << 8) & 0xFF00)) & HID_BUTTON_MASK));
}

static void __parse_button(u8* data, WPADStatus* status) {
    status->button = (u16)((u16)((u16)((u16)data[1] & 0xFF) | (u16)((u16)(data[2] << 8) & 0xFF00)) & HID_BUTTON_MASK);
}

void __a1_20_status_report(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL wasAttached = p_wpd->info.attach;
    BOOL enable = OSDisableInterrupts();
    WPADExtensionCallback callback;

    if (!p_wpd->handshakeFinished) {
        OSRestoreInterrupts(enable);
        return;
    }

    p_wpd->info.attach = (data[3] & 0x02) >> 1;
    p_wpd->info.lowBat = (data[3] & 0x01);
    p_wpd->info.led = (u8)((data[3] & 0xF0) >> 4);
    p_wpd->info.protocol = 0;
    p_wpd->info.firmware = (u8)(data[5] & 0xF0);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    p_wpd->info.dpd = (data[3] & 0x08) >> 3;
    p_wpd->info.speaker = (data[3] & 0x04) >> 2;

    if (p_wpd->devType == WPAD_DEV_BALANCE_CHECKER) {
        p_wpd->info.battery = p_wpd->blcBattery;
    } else if (data[6] >= 0x55) {
        p_wpd->info.battery = WPAD_BATTERY_LEVEL_MAX;
    } else if (data[6] >= 0x44) {
        p_wpd->info.battery = WPAD_BATTERY_LEVEL_HIGH;
    } else if (data[6] >= 0x33) {
        p_wpd->info.battery = WPAD_BATTERY_LEVEL_MEDIUM;
    } else if (data[6] >= 0x03) {
        p_wpd->info.battery = WPAD_BATTERY_LEVEL_LOW;
    } else {
        p_wpd->info.battery = WPAD_BATTERY_LEVEL_CRITICAL;
    }

    if (p_wpd->info.attach) {
        if (!wasAttached) {
            _wpadExtInitRetryCnt[chan] = 0;
            callback = p_wpd->extensionCallback;
            __wpadInitExtension(chan);
            p_wpd->devType = WPAD_DEV_INITIALIZING;
            p_wpd->devMode = 0;
            __wpadInitCert(chan);
            if (callback) {
                callback(chan, WPAD_DEV_INITIALIZING);
            }
        }
    } else {
        p_wpd->devType = WPAD_DEV_CORE;
        p_wpd->devMode = 0;
        WPADiClearQueue(&p_wpd->extCmdQueue);
        WPADiSendSetReportType(&p_wpd->extCmdQueue, p_wpd->dataFormat, p_wpd->savePower, NULL);
        if (wasAttached) {
            p_wpd->extWasDisconnected = 1;
            p_wpd->reconnectExtMs = 300;
            __wpadInitCert(chan);
            if (p_wpd->extensionCallback) {
                p_wpd->extensionCallback(chan, WPAD_DEV_CORE);
            }
        }
    }

    if (p_wpd->infoOut) {
        memcpy(p_wpd->infoOut, &p_wpd->info, sizeof(WPADInfo));
        p_wpd->infoOut = NULL;
    }

    __wpadCopyLastStatus(chan, status);
    __parse_button_keep_ext(data, status);
    if (status->dev != p_wpd->devType) {
        status->dev = p_wpd->devType;
        status->err = WPAD_ERR_INVALID;
    }

    if (p_wpd->cmdBlkCallback && p_wpd->statusReqBusy) {
        p_wpd->cmdBlkCallback(chan, WPAD_ERR_OK);
        p_wpd->cmdBlkCallback = NULL;
    }
    p_wpd->statusReqBusy = 0;

    OSRestoreInterrupts(enable);
}

void __a1_21_user_data(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();
    u16 reqType;
    u16 addr;
    u16 reqAddr;
    u8 err;
    u8 len;
    s16 offset;
    s32 result;

    err = (u8)(data[3] & 0x0F);
    if (err != 0) {
        p_wpd->wmReadErr = -1;
        if (p_wpd->cmdBlkCallback) {
            if (!p_wpd->extensionCallback || p_wpd->extensionCallback != p_wpd->cmdBlkCallback) {
                p_wpd->cmdBlkCallback(chan, WPAD_ERR_TRANSFER);
            }
            p_wpd->cmdBlkCallback = NULL;
        }
        p_wpd->status = WPAD_ERR_OK;
    }

    len = (u8)((data[3] >> 4) + 1);
    addr = (u16)((u16)((u16)(data[4] << 8) & 0xFF00) | (u16)((u16)data[5] & 0xFF));
    reqAddr = (u16)(p_wpd->wmReadAddr & 0xFFFF);
    reqType = (u16)(p_wpd->wmReadAddr >> 16);
    offset = (s16)(addr - reqAddr);

    if (addr >= reqAddr && addr <= reqAddr + p_wpd->wmReadLength) {
        if (err == 0) {
            memcpy((u8*)p_wpd->wmReadDataPtr + offset, &data[6], len);
        }

        if (reqAddr + p_wpd->wmReadLength == addr + len) {
            result = p_wpd->wmReadErr < 0 ? WPAD_CETRANSFER : WPAD_CESUCCESS;

            if (reqType == 0x4A4 && (p_wpd->extState == 2 || p_wpd->extState == 3)) {
                WPADiDecode(chan, p_wpd->wmReadDataPtr, p_wpd->wmReadLength, reqAddr);
            }

            if ((p_wpd->wmReadAddr == WM_ADDR_MEM_DEV_CONFIG_0 && p_wpd->oldFw == FALSE) ||
                (p_wpd->wmReadAddr == WM_ADDR_MEM_176C && p_wpd->oldFw == TRUE)) {
                __wpadGetDevConfig(chan, result);
            }
            if (p_wpd->wmReadAddr == WM_REG_EXTENSION_CONFIG) {
                __wpadGetExtConfig(chan, result);
            }
            if (p_wpd->wmReadAddr == WM_REG_EXTENSION_F0 || p_wpd->wmReadAddr == WM_REG_EXTENSION_FA) {
                __wpadGetExtType(chan, result);
            }
            if (p_wpd->wmReadAddr == WM_REG_EXTENSION_EXT_TYPE_2) {
                __wpadGetExtType2(chan, result);
            }
            if (p_wpd->wmReadAddr == WM_REG_EXTENSION_40) {
                __wpadGetExtConfig2(chan, result);
            }
            if (p_wpd->wmReadAddr == WM_REG_EXTENSION_F3) {
                if (p_wpd->parseMPBuf == 3) {
                    p_wpd->parseMPState = 9;
                } else if (p_wpd->parseMPBuf == 4) {
                    p_wpd->parseMPState = 6;
                }
            }
            if (p_wpd->wmReadAddr == WM_ADDR_MEM_GAME_INFO_0) {
                __wpadGetGameInfo(chan, result, 0);
            }
            if (p_wpd->wmReadAddr == WM_ADDR_MEM_GAME_INFO_1) {
                __wpadGetGameInfo(chan, result, 1);
            }

            if (p_wpd->cmdBlkCallback) {
                p_wpd->cmdBlkCallback(chan, result);
                p_wpd->cmdBlkCallback = NULL;
            }
            p_wpd->status = WPAD_ERR_OK;
        }
    }

    __wpadCopyLastStatus(chan, status);
    __parse_button_keep_ext(data, status);
    if (status->dev != p_wpd->devType) {
        status->dev = p_wpd->devType;
        status->err = WPAD_ERR_INVALID;
    }

    OSRestoreInterrupts(enable);
}

void __a1_22_ack(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable = OSDisableInterrupts();
    u8 type;
    u8 err;
    s32 result;

    __wpadCopyLastStatus(chan, status);
    __parse_button_keep_ext(data, status);
    if (status->dev != p_wpd->devType) {
        status->dev = p_wpd->devType;
        status->err = WPAD_ERR_INVALID;
    }

    type = data[3];
    err = data[4];
    result = err == 0 ? WPAD_CESUCCESS : WPAD_CETRANSFER;

    if (p_wpd->lastReportId == type) {
        if (p_wpd->cmdBlkCallback) {
            p_wpd->cmdBlkCallback(chan, result);
            p_wpd->cmdBlkCallback = NULL;
        }
        p_wpd->status = WPAD_ERR_OK;
    }

    OSRestoreInterrupts(enable);
}

static s16 __clamp(s16 value, s16 min, s16 max) {
    s16 result = value;

    if (value < min) {
        result = min;
    }
    if (value > max) {
        result = max;
    }

    return result;
}

void __parse_dpd_data(s32 chan, WPADStatus** p_status, u8 fmt, u8* p_data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    u8 i;
    u8 x;
    u8 y;
    u8 xy;
    f32 fx;
    f32 fy;

    if (p_wpd->dpdBusy) {
        (*p_status)->err = WPAD_ERR_INVALID;
        return;
    }

    if (fmt == WPAD_DPD_STANDARD) {
        for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
            if (i * 3 + 2 < len) {
                x = *(p_data + i * 3);
                y = *(p_data + i * 3 + 1);
                xy = *(p_data + i * 3 + 2);

                (*p_status)->obj[i].x = (s16)((s16)((s16)(((u16)x) & 0xFF) | (u16)(((u16)xy & 0x30) << 4)));
                (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)((s16)(((u16)y) & 0xFF) | (u16)(((u16)xy & 0xC0) << 2)));
                (*p_status)->obj[i].size = (u16)(((xy & 0xF) & 0xFF));
                (*p_status)->obj[i].size = (u8)((f32)((*p_status)->obj[i].size) * (f32)((*p_status)->obj[i].size) * 3.141592f);
                if ((*p_status)->obj[i].size == 0 || (*p_status)->obj[i].x == (s16)(WPAD_DPD_IMG_RESO_WX - 1) ||
                    (*p_status)->obj[i].y == (s16)(WPAD_DPD_IMG_RESO_WY - 1)) {
                    (*p_status)->obj[i].x = (s16)0;
                    (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1);
                    (*p_status)->obj[i].size = 0;
                }
                (*p_status)->obj[i].traceId = i;
            } else {
                (*p_status)->obj[i].x = (s16)0;
                (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1);
                (*p_status)->obj[i].size = 0;
                (*p_status)->obj[i].traceId = i;
            }
        }
    } else if (fmt == WPAD_DPD_BASIC) {
        for (i = 0; i < WPAD_DPD_MAX_OBJECTS; ++i) {
            x = *(p_data + i * 3 - (i / 2));
            y = *(p_data + i * 3 - (i / 2) + 1);
            xy = *(p_data + (i / 2) * 5 + 2);

            if ((i % 2) == 0) {
                (*p_status)->obj[i].x = (s16)((s16)((s16)(((u16)x) & 0xFF) | (u16)(((u16)(xy & 0x30)) << 4)));
                (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)((s16)(((u16)y) & 0xFF) | (u16)(((u16)(xy & 0xC0)) << 2)));
            } else {
                (*p_status)->obj[i].x = (s16)((s16)((s16)(((u16)x) & 0xFF) | (u16)(((u16)(xy & (u8)(0x30 >> 4))) << 8)));
                (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)((s16)(((u16)y) & 0xFF) | (u16)(((u16)(xy & (u8)(0xC0 >> 4))) << 6)));
            }
            if ((*p_status)->obj[i].x == (s16)(WPAD_DPD_IMG_RESO_WX - 1) || (*p_status)->obj[i].y == (s16)(WPAD_DPD_IMG_RESO_WY - 1)) {
                (*p_status)->obj[i].x = (s16)0;
                (*p_status)->obj[i].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1);
                (*p_status)->obj[i].size = 0;
            } else {
                (*p_status)->obj[i].size = 12;
            }
            (*p_status)->obj[i].traceId = i;
        }
    }

    for (i = 0; i < WPAD_DPD_MAX_OBJECTS; i++) {
        if ((*p_status)->obj[i].x != 0 || (*p_status)->obj[i].y != WPAD_DPD_IMG_RESO_WY - 1) {
            WPADStatus* p_out = *p_status;

            fx = (f32)(*p_status)->obj[i].x + _dpdOffsetX[chan] - _dpdCenterX[chan];
            fy = (f32)(*p_status)->obj[i].y + _dpdOffsetY[chan] - _dpdCenterY[chan];
            p_out->obj[i].x = (s16)(_dpdCenterX[chan] + (fx * (f32)cos(-1.0f * _dpdAngle[chan]) -
                                                         fy * (f32)sin(-1.0f * _dpdAngle[chan])));
            (*p_status)->obj[i].y = (s16)(_dpdCenterY[chan] + (fx * (f32)sin(-1.0f * _dpdAngle[chan]) +
                                                               fy * (f32)cos(-1.0f * _dpdAngle[chan])));
        }
    }
}

#define EXP(p_status) ((WPADStatusEx*)*(p_status))->exp

void __parse_dpdex_data(s32 chan, WPADStatus** p_status, u8 index, u8* p_data, u8 len) {
    (*p_status)->obj[index].x = (s16)((s16)((u16)p_data[0] & 0xFF) | (u16)((u16)(p_data[2] & 0x30) << 4));
    (*p_status)->obj[index].y = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)((s16)((u16)p_data[1] & 0xFF) | (u16)((u16)(p_data[2] & 0xC0) << 2)));
    EXP(p_status)[index].pixel = (u16)(((s16)((p_data[7] << 8) & 0xFF00) | p_data[8]) << 6);
    EXP(p_status)[index].radius = (s8)(p_data[2] & 0x0F);
    EXP(p_status)[index].range_x1 = (s16)((s8)p_data[3] == -1 ? 0 : p_data[3]);
    EXP(p_status)[index].range_y1 = (s16)((s8)p_data[4] == -1 ? 0 : p_data[4]);
    EXP(p_status)[index].range_x2 = (s16)((s8)p_data[5] == -1 ? 0 : p_data[5]);
    EXP(p_status)[index].range_y2 = (s16)((s8)p_data[6] == -1 ? 0 : p_data[6]);
    EXP(p_status)[index].range_x1 = (s16)(EXP(p_status)[index].range_x1 << 3);
    EXP(p_status)[index].range_y1 = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)(EXP(p_status)[index].range_y1 << 3));
    EXP(p_status)[index].range_x2 = (s16)(EXP(p_status)[index].range_x2 << 3);
    EXP(p_status)[index].range_y2 = (s16)(WPAD_DPD_IMG_RESO_WY - 1 - (s16)(EXP(p_status)[index].range_y2 << 3));
    (*p_status)->obj[index].size =
        (u16)(3.141592f * ((f32)EXP(p_status)[index].radius * (f32)EXP(p_status)[index].radius));

    if ((*p_status)->obj[index].size == 0 || (*p_status)->obj[index].x == WPAD_DPD_IMG_RESO_WX - 1 ||
        (*p_status)->obj[index].y == WPAD_DPD_IMG_RESO_WY - 1 || EXP(p_status)[index].radius == 15) {
        (*p_status)->obj[index].x = 0;
        (*p_status)->obj[index].y = WPAD_DPD_IMG_RESO_WY - 1;
        (*p_status)->obj[index].size = 0;
        EXP(p_status)[index].pixel = 0;
        EXP(p_status)[index].radius = 0;
    }
    (*p_status)->obj[index].traceId = index;
}

#define CL(p_status) ((WPADCLStatus*)*(p_status))

void __parse_cl_data(s32 chan, WPADStatus** p_status, u8 mode, u8* p_data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    switch (mode) {
    case 2:
        CL(p_status)->clLStickX = (s16)((s16)((s16)((s16)p_data[0] << 2) & (s16)0xFFFC) | (s16)((s16)((s16)p_data[4]) & 3));
        CL(p_status)->clRStickX = (s16)((s16)((s16)((s16)p_data[1] << 2) & (s16)0xFFFC) | (s16)((s16)((s16)p_data[4] >> 2) & 3));
        CL(p_status)->clLStickY = (s16)((s16)((s16)((s16)p_data[2] << 2) & (s16)0xFFFC) | (s16)((s16)((s16)p_data[4] >> 4) & 3));
        CL(p_status)->clRStickY = (s16)((s16)((s16)((s16)p_data[3] << 2) & (s16)0xFFFC) | (s16)((s16)((s16)p_data[4] >> 6) & 3));
        CL(p_status)->clTriggerL = p_data[5];
        CL(p_status)->clTriggerR = (u8)(len < 9 ? 0 : p_data[6]);
        CL(p_status)->clButton = (u16)(len < 9 ? 0 : (u16)((u16)((u16)(p_data[7] << 8) & 0xFF00) | (u16)((u16)p_data[8] & 0xFF)) ^ 0xFFFF);
        break;

    case 3:
        CL(p_status)->clLStickX = (s16)((s16)((s16)p_data[0] & 0xFF) << 2);
        CL(p_status)->clRStickX = (s16)((s16)((s16)p_data[1] & 0xFF) << 2);
        CL(p_status)->clLStickY = (s16)((s16)((s16)p_data[2] & 0xFF) << 2);
        CL(p_status)->clRStickY = (s16)((s16)((s16)p_data[3] & 0xFF) << 2);
        CL(p_status)->clTriggerL = p_data[4];
        CL(p_status)->clTriggerR = p_data[5];
        CL(p_status)->clButton = (u16)(len < 8 ? 0 : (u16)((u16)((u16)(p_data[6] << 8) & 0xFF00) | (u16)((u16)p_data[7] & 0xFF)) ^ 0xFFFF);
        break;

    default:
        CL(p_status)->clLStickX = (s16)((p_data[0] & 0x3F) << 4);
        CL(p_status)->clLStickY = (s16)((p_data[1] & 0x3F) << 4);
        CL(p_status)->clRStickX = (s16)((s16)((s16)((s16)((s16)p_data[0] >> 3) & 0x18) | (s16)((s16)((s16)p_data[1] >> 5) & 0x06) | (s16)((s16)((s16)p_data[2] >> 7) & 0x01)) << 5);
        CL(p_status)->clRStickY = (s16)((p_data[2] & 0x1F) << 5);
        CL(p_status)->clTriggerL = (u8)((u8)((u8)((u8)(p_data[2] >> 2) & 0x18) | (u8)((u8)(p_data[3] >> 5) & 0x07)) << 3);
        CL(p_status)->clTriggerR = (u8)((p_data[3] & 0x1F) << 3);
        CL(p_status)->clButton = (u16)((u16)((u16)((u16)(p_data[4] << 8) & 0xFF00) | (u16)((u16)p_data[5] & 0xFF)) ^ 0xFFFF);
        break;
    }

    if (p_wpd->devType == WPAD_DEV_CLASSIC) {
        CL(p_status)->clLStickX -= 512;
        CL(p_status)->clLStickY -= 512;
        CL(p_status)->clRStickX -= 512;
        CL(p_status)->clRStickY -= 512;
    } else if (p_wpd->devType != WPAD_DEV_TAIKO) {
        CL(p_status)->clLStickX -= 512;
        CL(p_status)->clLStickY -= 512;
    }

    if (!p_wpd->calibrated) {
        p_wpd->calibrated = 1;

        if (p_wpd->devType != WPAD_DEV_TAIKO) {
            p_wpd->extConf.cl.lstk.x = CL(p_status)->clLStickX;
            p_wpd->extConf.cl.lstk.y = CL(p_status)->clLStickY;
        } else {
            p_wpd->extConf.cl.lstk.x = 0;
            p_wpd->extConf.cl.lstk.y = 0;
        }

        if (p_wpd->devType == WPAD_DEV_CLASSIC) {
            p_wpd->extConf.cl.rstk.x = CL(p_status)->clRStickX;
            p_wpd->extConf.cl.rstk.y = CL(p_status)->clRStickY;
            p_wpd->extConf.cl.triggerL = CL(p_status)->clTriggerL;
            p_wpd->extConf.cl.triggerR = CL(p_status)->clTriggerR;
        } else {
            p_wpd->extConf.cl.rstk.x = 0;
            p_wpd->extConf.cl.rstk.y = 0;
            p_wpd->extConf.cl.triggerL = 0;
            p_wpd->extConf.cl.triggerR = 0;
        }
    }

    if (p_wpd->devType != WPAD_DEV_TAIKO) {
        CL(p_status)->clLStickX = __clamp((s16)(CL(p_status)->clLStickX - p_wpd->extConf.cl.lstk.x), -512, 511);
        CL(p_status)->clLStickY = __clamp((s16)(CL(p_status)->clLStickY - p_wpd->extConf.cl.lstk.y), -512, 511);
    } else {
        CL(p_status)->clLStickX = __clamp((s16)(CL(p_status)->clLStickX - p_wpd->extConf.cl.lstk.x), 0, 1024);
        CL(p_status)->clLStickY = __clamp((s16)(CL(p_status)->clLStickY - p_wpd->extConf.cl.lstk.y), 0, 1024);
    }

    if (p_wpd->devType == WPAD_DEV_CLASSIC) {
        CL(p_status)->clRStickX = __clamp((s16)(CL(p_status)->clRStickX - p_wpd->extConf.cl.rstk.x), -512, 511);
        CL(p_status)->clRStickY = __clamp((s16)(CL(p_status)->clRStickY - p_wpd->extConf.cl.rstk.y), -512, 511);

        if (CL(p_status)->clTriggerL > TRIGGER_THRESHOLD) {
            CL(p_status)->clButton |= WPAD_CL_TRIGGER_L;
        }
        if (CL(p_status)->clTriggerR > TRIGGER_THRESHOLD) {
            CL(p_status)->clButton |= WPAD_CL_TRIGGER_R;
        }
        CL(p_status)->clTriggerL = 0;
        CL(p_status)->clTriggerR = 0;
    }

    if (_wpadCLCompt[chan]) {
        CL(p_status)->clRStickX = 0;
        CL(p_status)->clRStickY = 0;
        CL(p_status)->clTriggerL = 0;
        CL(p_status)->clTriggerR = 0;
    }
}

#define BL(p_status) ((WPADBLStatus*)*(p_status))

void __parse_bl_data(s32 chan, WPADStatus** p_status, u8 mode, u8* p_data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    int battery;

    BL(p_status)->press[0] = (u16)((u16)((u16)(p_data[0] << 8) & 0xFF00) | (u16)((u16)p_data[1] & 0xFF));
    BL(p_status)->press[1] = (u16)((u16)((u16)(p_data[2] << 8) & 0xFF00) | (u16)((u16)p_data[3] & 0xFF));
    BL(p_status)->press[2] = (u16)((u16)((u16)(p_data[4] << 8) & 0xFF00) | (u16)((u16)p_data[5] & 0xFF));
    BL(p_status)->press[3] = (u16)((u16)((u16)(p_data[6] << 8) & 0xFF00) | (u16)((u16)p_data[7] & 0xFF));
    BL(p_status)->temp = (s8)p_data[8];
    BL(p_status)->battery = p_data[10];

    battery = BL(p_status)->battery * 2;
    if (battery >= 260) {
        p_wpd->blcBattery = 4;
    } else if (battery >= 250 && battery < 260) {
        p_wpd->blcBattery = 3;
    } else if (battery >= 240 && battery < 250) {
        p_wpd->blcBattery = 2;
    } else if (battery >= 212 && battery < 240) {
        p_wpd->blcBattery = 1;
    } else {
        p_wpd->blcBattery = 0;
    }

    if (!p_wpd->calibrated) {
        p_wpd->calibrated = 1;
    }
}

#define VS(p_status) ((WPADVSStatus*)*(p_status))

void __parse_vs_data(s32 chan, WPADStatus** p_status, u8 fmt, u8* p_data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    VS(p_status)->at_0x40 = p_data[0];
    VS(p_status)->at_0x36[0] = (u16)((u16)((u16)(p_data[1] << 2) & 0xFFFC) | (u16)((u16)(p_data[6] >> 6) & 3));
    VS(p_status)->at_0x36[1] = (u16)((u16)((u16)(p_data[2] << 2) & 0xFFFC) | (u16)((u16)(p_data[6] >> 4) & 3));
    VS(p_status)->at_0x36[2] = (u16)((u16)((u16)(p_data[3] << 2) & 0xFFFC) | (u16)((u16)(p_data[6] >> 2) & 3));
    VS(p_status)->at_0x36[3] = (u16)((u16)((u16)(p_data[4] << 2) & 0xFFFC) | (u16)((u16)p_data[6] & 3));
    VS(p_status)->at_0x36[4] = (u16)((u16)((u16)(p_data[5] << 2) & 0xFFFC) | (u16)((u16)(p_data[7] >> 6) & 3));
    VS(p_status)->at_0x34 = p_data[8];
    VS(p_status)->at_0x2a[0] = (u16)((u16)((u16)(p_data[9] << 2) & 0xFFFC) | (u16)((u16)(p_data[14] >> 6) & 3));
    VS(p_status)->at_0x2a[1] = (u16)((u16)((u16)(p_data[10] << 2) & 0xFFFC) | (u16)((u16)(p_data[14] >> 4) & 3));
    VS(p_status)->at_0x2a[2] = (u16)((u16)((u16)(p_data[11] << 2) & 0xFFFC) | (u16)((u16)(p_data[14] >> 2) & 3));
    VS(p_status)->at_0x2a[3] = (u16)((u16)((u16)(p_data[12] << 2) & 0xFFFC) | (u16)((u16)p_data[14] & 3));
    VS(p_status)->at_0x2a[4] = (u16)((u16)((u16)(p_data[13] << 2) & 0xFFFC) | (u16)((u16)(p_data[15] >> 6) & 3));
    VS(p_status)->at_0x42 = (u16)((u16)((u16)(p_data[7] << 4) & 0xF3F0) | (u16)((u16)(p_data[15] >> 2) & 0x0F));

    if (p_wpd->currPwmDuty < 8) {
        VS(p_status)->at_0x44 = 0xFF;
    } else {
        VS(p_status)->at_0x44 = (u8)(p_data[15] & 3);
    }
}

#define MP(p_status) ((WPADMPStatus*)*(p_status))

static void __parse_mp_gyro(WPADStatus** p_status, u8* p_data) {
    MP(p_status)->pitch = (s16)((s16)((u16)p_data[2] & 0xFF) | (u16)((u16)(p_data[5] & 0xFC) << 6));
    MP(p_status)->yaw = (s16)((s16)((u16)p_data[0] & 0xFF) | (u16)((u16)(p_data[3] & 0xFC) << 6));
    MP(p_status)->roll = (s16)((s16)((u16)p_data[1] & 0xFF) | (u16)((u16)(p_data[4] & 0xFC) << 6));
}

void __parse_mp_data(s32 chan, WPADStatus** p_status, u8 mode, u8* p_data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADMPStatus* prev;
    s16 x;
    s16 y;
    u8 connected;

    if (p_wpd->noParseMplsCount) {
        p_wpd->noParseMplsCount--;
        (*p_status)->err = WPAD_ERR_INVALID;
    }

    if ((*p_status)->err != WPAD_ERR_OK) {
        return;
    }

    if (mode == 4) {
        if ((p_data[5] & 3) == 2) {
            MP(p_status)->stat = (u8)((u8)(((p_data[3] & 3) << 2) | (p_data[4] & 3)) | 0x80);
            __parse_mp_gyro(p_status, p_data);
        } else {
            (*p_status)->err = WPAD_ERR_CORRUPTED;
        }
    } else if (mode == 5 || mode == 7) {
        prev = (WPADMPStatus*)&p_wpd->rxBufs[(u8)(p_wpd->rxBufIndex ? 0 : 1)];

        if (p_data[5] & 1) {
            MP(p_status)->stat = 0;
            (*p_status)->err = WPAD_ERR_CORRUPTED;
        } else if (!(p_data[5] & 2)) {
            MP(p_status)->pitch = prev->pitch;
            MP(p_status)->yaw = prev->yaw;
            MP(p_status)->roll = prev->roll;
            MP(p_status)->stat = prev->stat;

            if ((p_data[0] == 0xFF && p_data[1] == 0xFF) || p_wpd->parseMPState != 5 ||
                (p_wpd->devType == WPAD_DEV_MPLS_PT_FS && p_wpd->devMode != 5) ||
                (p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC && p_wpd->devMode != 7) ||
                p_wpd->devType == WPAD_DEV_MPLS_PT_FUTURE) {
                MP(p_status)->stat &= 0xBF;
            } else {
                MP(p_status)->stat |= (p_data[4] & 1) | 0x40;

                if (p_wpd->devType == WPAD_DEV_MPLS_PT_FS) {
                    MP(p_status)->ext.fs.fsStickX = (s8)p_data[0];
                    MP(p_status)->ext.fs.fsStickY = (s8)p_data[1];
                    MP(p_status)->ext.fs.fsAccX = (s16)((s16)((s16)((s16)((s16)p_data[2] << 2) & (s16)0xFFFC) | (s16)((s16)(p_data[5] >> 3) & 2)) - p_wpd->extConf.fs.acc_0g.x);
                    MP(p_status)->ext.fs.fsAccY = (s16)((s16)((s16)((s16)((s16)p_data[3] << 2) & (s16)0xFFFC) | (s16)((s16)(p_data[5] >> 4) & 2)) - p_wpd->extConf.fs.acc_0g.y);
                    MP(p_status)->ext.fs.fsAccZ = (s16)((s16)((s16)((s16)((s16)p_data[4] << 2) & (s16)0xFFF8) | (s16)((s16)(p_data[5] >> 5) & 6)) - p_wpd->extConf.fs.acc_0g.z);
                    (*p_status)->button |= (u16)((~p_data[5] & 0x0C) << 11);

                    if (!p_wpd->calibrated) {
                        p_wpd->calibrated = 1;
                        p_wpd->extConf.fs.stick.x = MP(p_status)->ext.fs.fsStickX;
                        p_wpd->extConf.fs.stick.y = MP(p_status)->ext.fs.fsStickY;
                    }

                    x = (s16)((u8)MP(p_status)->ext.fs.fsStickX - (u8)p_wpd->extConf.fs.stick.x);
                    y = (s16)((u8)MP(p_status)->ext.fs.fsStickY - (u8)p_wpd->extConf.fs.stick.y);

                    if (x < -128) {
                        MP(p_status)->ext.fs.fsStickX = -128;
                    } else if (x > 127) {
                        MP(p_status)->ext.fs.fsStickX = 127;
                    } else {
                        MP(p_status)->ext.fs.fsStickX = (s8)x;
                    }

                    if (y < -128) {
                        MP(p_status)->ext.fs.fsStickY = -128;
                    } else if (y > 127) {
                        MP(p_status)->ext.fs.fsStickY = 127;
                    } else {
                        MP(p_status)->ext.fs.fsStickY = (s8)y;
                    }
                } else if (p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC) {
                    CL(p_status)->clLStickX = (s16)((p_data[0] & 0x3E) << 4);
                    CL(p_status)->clLStickY = (s16)((p_data[1] & 0x3E) << 4);
                    CL(p_status)->clRStickX = (s16)((s16)((s16)((s16)((s16)p_data[0] >> 3) & 0x18) | (s16)((s16)((s16)p_data[1] >> 5) & 0x06) | (s16)((s16)((s16)p_data[2] >> 7) & 0x01)) << 5);
                    CL(p_status)->clRStickY = (s16)((p_data[2] & 0x1F) << 5);
                    CL(p_status)->clTriggerL = (u8)((u8)((u8)((u8)(p_data[2] >> 2) & 0x18) | (u8)((u8)(p_data[3] >> 5) & 0x07)) << 3);
                    CL(p_status)->clTriggerR = (u8)((p_data[3] & 0x1F) << 3);
                    CL(p_status)->clButton =
                        (u16)(((p_data[0] & 1) | ((p_data[1] & 1) << 1) | (((p_data[4] & 0xFE) << 8) | (p_data[5] & 0xFC))) ^
                              0xFEFF);

                    CL(p_status)->clLStickX -= 512;
                    CL(p_status)->clLStickY -= 512;
                    CL(p_status)->clRStickX -= 512;
                    CL(p_status)->clRStickY -= 512;

                    if (!p_wpd->calibrated) {
                        p_wpd->calibrated = 1;
                        p_wpd->extConf.cl.lstk.x = CL(p_status)->clLStickX;
                        p_wpd->extConf.cl.lstk.y = CL(p_status)->clLStickY;
                        p_wpd->extConf.cl.rstk.x = CL(p_status)->clRStickX;
                        p_wpd->extConf.cl.rstk.y = CL(p_status)->clRStickY;
                        p_wpd->extConf.cl.triggerL = CL(p_status)->clTriggerL;
                        p_wpd->extConf.cl.triggerR = CL(p_status)->clTriggerR;
                    }

                    CL(p_status)->clLStickX =
                        __clamp((s16)(CL(p_status)->clLStickX - p_wpd->extConf.cl.lstk.x), -512, 511);
                    CL(p_status)->clLStickY =
                        __clamp((s16)(CL(p_status)->clLStickY - p_wpd->extConf.cl.lstk.y), -512, 511);
                    CL(p_status)->clRStickX = __clamp((s16)(CL(p_status)->clRStickX - p_wpd->extConf.cl.rstk.x), -512, 511);
                    CL(p_status)->clRStickY = __clamp((s16)(CL(p_status)->clRStickY - p_wpd->extConf.cl.rstk.y), -512, 511);

                    if (CL(p_status)->clTriggerL > TRIGGER_THRESHOLD) {
                        CL(p_status)->clButton |= WPAD_CL_TRIGGER_L;
                    }
                    if (CL(p_status)->clTriggerR > TRIGGER_THRESHOLD) {
                        CL(p_status)->clButton |= WPAD_CL_TRIGGER_R;
                    }
                    CL(p_status)->clTriggerL = 0;
                    CL(p_status)->clTriggerR = 0;
                }
            }
        } else {
            MP(p_status)->ext = prev->ext;
            (*p_status)->button |= prev->button & FS_BUTTON_MASK;
            MP(p_status)->stat = (u8)((u8)(((p_data[3] & 3) << 2) | (p_data[4] & 3)) | 0x80);
            if (MP(p_status)->stat & 1) {
                MP(p_status)->stat |= prev->stat & 0x40;
            }
            __parse_mp_gyro(p_status, p_data);
        }
    } else {
        (*p_status)->err = WPAD_ERR_CORRUPTED;
    }

    if ((*p_status)->err != WPAD_ERR_OK) {
        return;
    }

    connected = p_wpd->hasReadExtType2;
    if (!(MP(p_status)->stat & 1)) {
        if (p_wpd->parseMPState != 5) {
            connected = 0;
        }
        p_wpd->hasReadExtType2 = 0;
        p_wpd->parseMPState = 0;
        p_wpd->devType = WPAD_DEV_MOTION_PLUS;
        MP(p_status)->stat &= 0xBE;
        if (connected && p_wpd->extensionCallback) {
            p_wpd->extensionCallback(chan, p_wpd->devType);
        }
    } else if (!connected && p_wpd->parseMPState == 0) {
        if (WPADiSendReadData(&p_wpd->extCmdQueue, p_wpd->wmReadDataBuf, 4, WM_REG_EXTENSION_EXT_TYPE_2, NULL)) {
            p_wpd->hasReadExtType2 = 1;
            p_wpd->parseMPState = 1;
        }
    }

    if (p_wpd->parseMPState == 2 || p_wpd->parseMPState == 9) {
        if (WPADiSendReadData(&p_wpd->extCmdQueue, p_wpd->wmReadDataBuf, 16, WM_REG_EXTENSION_40, NULL)) {
            p_wpd->parseMPState++;
        }
    } else if (p_wpd->parseMPState == 4) {
        p_wpd->parseMPState = 5;

        switch (_wpadDevType2[chan]) {
        case 0:
            p_wpd->devType = WPAD_DEV_MPLS_PT_FS;
            break;
        case 1:
            p_wpd->devType = WPAD_DEV_MPLS_PT_CLASSIC;
            break;
        case 3:
            if (__OSInIPL) {
                p_wpd->devType = WPAD_DEV_MPLS_PT_CLASSIC;
            } else {
                p_wpd->devType = WPAD_DEV_MPLS_PT_FUTURE;
            }
            break;
        default:
            p_wpd->devType = WPAD_DEV_MPLS_PT_FUTURE;
            break;
        }

        if (p_wpd->extensionCallback) {
            p_wpd->extensionCallback(chan, p_wpd->devType);
        }
    } else if (p_wpd->parseMPState == 6) {
        if (WPADiIsAvailableCmdQueue(&p_wpd->extCmdQueue, 2)) {
            WPADiSendWriteDataCmd(&p_wpd->extCmdQueue, 1, WM_REG_EXTENSION_F3, NULL);
            WPADiSendReadData(&p_wpd->extCmdQueue, &p_wpd->parseMPBuf, 1, WM_REG_EXTENSION_F3, NULL);
            p_wpd->parseMPState = 7;
        }
    }
}

#define FS(p_status) ((WPADFSStatus*)*(p_status))

static void __parse_fs_data(s32 chan, WPADStatus** p_status, u8* p_data) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    FS(p_status)->fsStickX = (s8)p_data[0];
    FS(p_status)->fsStickY = (s8)p_data[1];
    FS(p_status)->fsAccX = (s16)((s16)((s16)((s16)((s16)p_data[2] << 2) & (s16)0xFFFC) | (s16)((s16)(p_data[5] >> 2) & 3)) - p_wpd->extConf.fs.acc_0g.x);
    FS(p_status)->fsAccY = (s16)((s16)((s16)((s16)((s16)p_data[3] << 2) & (s16)0xFFFC) | (s16)((s16)(p_data[5] >> 4) & 3)) - p_wpd->extConf.fs.acc_0g.y);
    FS(p_status)->fsAccZ = (s16)((s16)((s16)((s16)((s16)p_data[4] << 2) & (s16)0xFFFC) | (s16)((s16)(p_data[5] >> 6) & 3)) - p_wpd->extConf.fs.acc_0g.z);
    (*p_status)->button |= (u16)((~p_data[5] & 0x03) << 13);

    if (!p_wpd->calibrated) {
        p_wpd->calibrated = 1;
        p_wpd->extConf.fs.stick.x = FS(p_status)->fsStickX;
        p_wpd->extConf.fs.stick.y = FS(p_status)->fsStickY;
    }

    FS(p_status)->fsStickX = (s8)__clamp((s16)((u8)FS(p_status)->fsStickX - (u8)p_wpd->extConf.fs.stick.x), -128, 127);
    FS(p_status)->fsStickY = (s8)__clamp((s16)((u8)FS(p_status)->fsStickY - (u8)p_wpd->extConf.fs.stick.y), -128, 127);
}

static void __parse_bk_data(WPADStatus** p_status, u8* p_data, u8 len) {
    u16 i;

    for (i = 0; i < len; i++) {
        ((WPADBKStatus*)*p_status)->bulk[i] = p_data[i];
    }
}

#define TR(p_status) ((WPADTRStatus*)*(p_status))

static void __parse_tr_data(WPADStatus** p_status, u8* p_data) {
    TR(p_status)->brake = p_data[2];
    TR(p_status)->mascon = p_data[3];
    TR(p_status)->trButton = (u16)((u16)((u16)((u16)(p_data[6] << 8) & 0xFF00) | (u16)((u16)p_data[7] & 0xFF)) ^ 0xFFFF);
}

#define DRW(p_status) ((WPADDRWStatus*)*(p_status))

static void __parse_drw_data(WPADStatus** p_status, u8* p_data) {
    DRW(p_status)->x = (s16)((u16)((u16)(p_data[2] & 0x0F) << 8) | (s16)((u16)p_data[0] & 0xFF));
    DRW(p_status)->y = (s16)((u16)((u16)(p_data[2] & 0xF0) << 4) | (s16)((u16)p_data[1] & 0xFF));
    DRW(p_status)->pressure = (s16)((u16)((u16)(p_data[5] & 0x0C) << 6) | (s16)((u16)p_data[3] & 0xFF));
    (*p_status)->button |= (u16)((~p_data[5] & 0x03) << 13);
}

void __parse_ext_data(s32 chan, WPADStatus* p_status, u8 mode, u8* data, u8 len) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADStatus* status = p_status;
    s8 err;

    if (p_wpd->extErr == WPAD_ERR_NO_CONTROLLER) {
        p_wpd->extErr = status->err;
        p_wpd->extDevType = p_wpd->devType;
        p_wpd->extDataLength = len;
        memcpy(p_wpd->extDataBuf, data, len);
    }

    if (status->err == WPAD_ERR_OK) {
        if (memcmp(data, _zeroData, len) == 0) {
            status->err = WPAD_ERR_INVALID;
        } else if (memcmp(data, _invalidData, len) == 0) {
            status->err = WPAD_ERR_CORRUPTED;
            p_wpd->noParseExtCount = 3;
        } else if (!p_wpd->info.attach) {
            status->err = WPAD_ERR_CORRUPTED;
            p_wpd->noParseExtCount = 3;
        } else if (p_wpd->noParseExtCount) {
            status->err = WPAD_ERR_CORRUPTED;
            p_wpd->noParseExtCount--;
        }
    }

    if (p_wpd->extErr == WPAD_ERR_OK && status->err == WPAD_ERR_CORRUPTED) {
        p_wpd->extErr = WPAD_ERR_CORRUPTED;
    }
    if (p_wpd->extDevType != p_wpd->devType) {
        p_wpd->extErr = WPAD_ERR_INVALID;
    }

    if (p_wpd->extErr == WPAD_ERR_OK) {
        p_wpd->noParseExtCount = 0;
        WPADiDecode(chan, p_wpd->extDataBuf, p_wpd->extDataLength, 0);

        if (p_wpd->devType == WPAD_DEV_FS) {
            __parse_fs_data(chan, &p_status, p_wpd->extDataBuf);
        } else if (p_wpd->devType == WPAD_DEV_CLASSIC ||
            p_wpd->devType == WPAD_DEV_GUITAR ||
            p_wpd->devType == WPAD_DEV_DRUM ||
            p_wpd->devType == WPAD_DEV_TAIKO ||
            p_wpd->devType == WPAD_DEV_TURNTABLE) {
            __parse_cl_data(chan, &p_status, p_wpd->devMode, p_wpd->extDataBuf, p_wpd->extDataLength);
        } else if (p_wpd->devType == WPAD_DEV_BULK_1 ||
            p_wpd->devType == WPAD_DEV_BULK_2 ||
            p_wpd->devType == WPAD_DEV_BULK_3 ||
            p_wpd->devType == WPAD_DEV_BULK_4 ||
            p_wpd->devType == WPAD_DEV_BULK_5 ||
            p_wpd->devType == WPAD_DEV_BULK_6 ||
            p_wpd->devType == WPAD_DEV_BULK_7 ||
            p_wpd->devType == WPAD_DEV_BULK_8) {
            __parse_bk_data(&p_status, p_wpd->extDataBuf, p_wpd->extDataLength);
        } else if (p_wpd->devType == WPAD_DEV_TRAIN) {
            __parse_tr_data(&p_status, p_wpd->extDataBuf);
        } else if (p_wpd->devType == WPAD_DEV_DRAWING) {
            __parse_drw_data(&p_status, p_wpd->extDataBuf);
        } else if (p_wpd->devType == WPAD_DEV_BALANCE_CHECKER) {
            __parse_bl_data(chan, &p_status, p_wpd->devMode, p_wpd->extDataBuf, p_wpd->extDataLength);
        } else if (p_wpd->devType == WPAD_DEV_VSM) {
            __parse_vs_data(chan, &p_status, (u8)p_wpd->dataFormat, p_wpd->extDataBuf, p_wpd->extDataLength);
        } else if (p_wpd->devType == WPAD_DEV_MOTION_PLUS ||
            p_wpd->devType == WPAD_DEV_MPLS_PT_FS ||
            p_wpd->devType == WPAD_DEV_MPLS_PT_CLASSIC ||
            p_wpd->devType == WPAD_DEV_MPLS_PT_FUTURE) {
            __parse_mp_data(chan, &p_status, p_wpd->devMode, p_wpd->extDataBuf, p_wpd->extDataLength);
        }
    }

    // this report is parsed when the next one arrives
    err = status->err;
    status->err = p_wpd->extErr;
    p_wpd->extErr = err;
    p_wpd->extDevType = p_wpd->devType;
    p_wpd->extDataLength = len;
    memcpy(p_wpd->extDataBuf, data, len);
}

static void __parse_acc_data(u8 chan, WPADStatus** p_status, u8* data) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    (*p_status)->accX = (s16)((s16)((s16)((s16)((s16)data[3] << 2) & (s16)0xFFFC) | (s16)((s16)(data[1] >> 5) & 3)) - p_wpd->devConf.acc_0g.x);
    (*p_status)->accY = (s16)((s16)((s16)((s16)((s16)data[4] << 2) & (s16)0xFFFC) | (s16)((s16)(data[2] >> 4) & 2)) - p_wpd->devConf.acc_0g.y);
    (*p_status)->accZ = (s16)((s16)((s16)((s16)((s16)data[5] << 2) & (s16)0xFFFC) | (s16)((s16)(data[2] >> 5) & 2)) - p_wpd->devConf.acc_0g.z);
}

void __a1_30_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
}

void __a1_31_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_acc_data(chan, &status, data);
}

void __a1_32_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_ext_data(chan, status, p_wpd->devMode, data + 3, 8);
}

void __a1_33_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADStatus* p_status = status;

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_acc_data(chan, &p_status, data);
    __parse_dpd_data(chan, &p_status, p_wpd->currentDpdCommand, data + 6, 12);
}

void __a1_34_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_ext_data(chan, status, p_wpd->devMode, data + 3, 19);
}

void __a1_35_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_acc_data(chan, &status, data);
    __parse_ext_data(chan, status, p_wpd->devMode, data + 6, 16);
}

void __a1_36_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADStatus* p_status = status;

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_dpd_data(chan, &p_status, p_wpd->currentDpdCommand, data + 3, 10);
    __parse_ext_data(chan, status, p_wpd->devMode, data + 13, 9);
}

void __a1_37_data_type(u8 chan, u8* data, WPADStatus* status) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    WPADStatus* p_status = status;

    __parse_button(data, status);
    p_wpd->info.nearempty = (data[1] & 0x80) >> 7;
    __parse_acc_data(chan, &p_status, data);
    __parse_dpd_data(chan, &p_status, p_wpd->currentDpdCommand, data + 6, 10);
    __parse_ext_data(chan, status, p_wpd->devMode, data + 16, 6);
}

void __a1_3d_data_type(u8 chan, u8* data, WPADStatus* status) {
    __parse_ext_data(chan, status, _wpdcb[chan]->devMode, data + 1, 21);
}

static void __parse_acc_data_1(s32 chan, WPADStatus* status, u8* data) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    status->accX = (s16)((s16)((s16)((s16)((s16)data[3] << 2) & (s16)0xFFFC) | (s16)((s16)(data[1] >> 6) & 2)) - p_wpd->devConf.acc_0g.x);
    status->accZ |= (s16)((s16)((s16)((s16)data[2] << 3) & (s16)0xFF00) | (s16)((s16)((s16)data[1] << 1) & 0xC0));
}

static void __parse_acc_data_2(s32 chan, WPADStatus* status, u8* data) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    status->accY = (s16)((s16)((s16)((s16)((s16)data[3] << 2) & (s16)0xFFFC) | (s16)((s16)(data[1] >> 6) & 2)) - p_wpd->devConf.acc_0g.y);
    status->accZ |= (s16)((s16)((s16)((s16)data[2] >> 1) & 0x30) | (s16)((s16)((s16)data[1] >> 3) & 0x0C));
}

void __a1_3e_data_type(u8 chan, u8* data, WPADStatus* p_status) {
    WPADStatus* status = p_status;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;

    if (!p_wpd->interleaveFlags) {
        memset(status, 0, WPAD_RX_DATASIZE);
    }

    __parse_button(data, status);
    p_wpd->info.nearempty = 0;
    __parse_acc_data_1(chan, status, data);
    __parse_dpdex_data(chan, &p_status, 0, data + 4, 0);
    __parse_dpdex_data(chan, &p_status, 1, data + 13, 0);

    enable = OSDisableInterrupts();
    p_wpd->interleaveFlags |= 1;
    if (p_wpd->interleaveFlags == 3) {
        status->accZ -= p_wpd->devConf.acc_0g.z;
        p_wpd->rxBufIndex = (u8)(p_wpd->rxBufIndex ? 0 : 1);
        p_wpd->interleaveFlags = 0;
    }
    OSRestoreInterrupts(enable);
}

void __a1_3f_data_type(u8 chan, u8* data, WPADStatus* p_status) {
    WPADStatus* status = p_status;
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;

    if (!p_wpd->interleaveFlags) {
        memset(status, 0, WPAD_RX_DATASIZE);
    }

    __parse_button(data, status);
    p_wpd->info.nearempty = 0;
    __parse_acc_data_2(chan, status, data);
    __parse_dpdex_data(chan, &p_status, 2, data + 4, 0);
    __parse_dpdex_data(chan, &p_status, 3, data + 13, 0);

    enable = OSDisableInterrupts();
    p_wpd->interleaveFlags |= 2;
    if (p_wpd->interleaveFlags == 3) {
        status->accZ -= p_wpd->devConf.acc_0g.z;
        p_wpd->rxBufIndex = (u8)(p_wpd->rxBufIndex ? 0 : 1);
        p_wpd->interleaveFlags = 0;
    }
    OSRestoreInterrupts(enable);
}

void __a1_unused_report(u8 chan, u8* data, WPADStatus* status) {
}

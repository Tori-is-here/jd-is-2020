#include <revolution/wud.h>

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <mem.h>
#include <revolution/nand.h>
#include <revolution/os.h>
#include <revolution/sc.h>
#include <revolution/wpad.h>
#include <revolution/wpad/bte.h>

#include "__wud.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

#define BT_VSC_NINTENDO_INSTALL_PATCH 0xFC4F
#define BT_VSC_NINTENDO_WRITE_PATCH 0xFC4C
#define BT_VSC_NINTENDO_0A 0xFC0A

// File through which the balance board pairing of one title is handed over.
#define WUD_WBC_FILE_PATH "/title/00010004/52464e4a/data/RPHealth.dat"
#define WUD_WBC_FILE_SIZE 0x4B000
#define WUD_WBC_INFO_OFFSET 0x4AF18
#define WUD_WBC_INFO_SIZE (s32)offsetof(WUDWBCInfo, pad)

void WUDSecurityCallback(tBTA_DM_SEC_EVT event, tBTA_DM_SEC* pData);
void WUDSearchCallback(tBTA_DM_SEARCH_EVT event, tBTA_DM_SEARCH* pData);
void WUDVendorSpecificCallback(UINT8 len, UINT8* pData);
void WUDDeviceStatusCallback(tBTM_DEV_STATUS status);
void WUDStoredLinkKeyCallback(void* p1);
void WUDPowerManagerCallback(BD_ADDR addr, tBTM_PM_STATUS status, UINT16 value, UINT8 hciStatus);

static void WUDiRemovePatch(void);
static void WUDiWritePatch(void);
static void WUDiInstallPatch(void);
static void WUDiInitDevice(void);

WUDControlBlock __rvl_wudcb;
static WUDDiscResp _discResp;
WUDDevInfo _work;
SCBtDeviceInfoArray _scArray;
static WUDWBCInfo _wbcInfo ATTRIBUTE_ALIGN(32);
BD_ADDR_PTR _dev_handle_to_bda[WUD_MAX_DEV_ENTRY];
static NANDFileInfo _wbcFile;
static NANDCommandBlock _wbcBlock;
u8 __WUDHandlerStack[0x1000] ATTRIBUTE_ALIGN(32);
static SCBtCmpDevInfoArray _scCmpArray;
u16 _dev_handle_queue_size[WUD_MAX_DEV_ENTRY];
u16 _dev_handle_notack_num[WUD_MAX_DEV_ENTRY];

static BOOL _initialized = FALSE;
static BOOL _stackReady = FALSE;
static BOOL _hideAfterSync = FALSE;
static u8 remove_patch[] = {0x00};
static u8 __bte_trace_level = 0;

// Balance board ("RVL-WBC") support. Nothing in this game turns it on, so whatever set these was stripped.
void* _wbcWork = NULL;
void (*_wbcInitCallback)(void) = NULL;
volatile BOOL _wbcEnabled = FALSE;
static u32 _wbcCheckSum = 0;
static s32 _wbcState = WUD_STATE_WBC_START;
static u8 _nandBusy = FALSE;

static u8 install_num = 0;
static u8 patch_num = 0;
static u32 addr = 0;
static s32 offset = 0;
static u32 size = 0;

static u8 _scFlush = FALSE;
static u8 _discNumResps;
static s8 _discRssi;
static u8 _syncOption;

// clang-format off
static u8 descriptor[] = {
    0x05, 0x01, // Usage Page (Generic Desktop Ctrls)
    0x09, 0x05, // Usage (Game Pad)

    0xA1, 0x01, // Collection (Application)

    0x85, 0x10,       // Report ID (16)
    0x15, 0x00,       // Logical Minimum (0)
    0x26, 0xFF, 0x00, // Logical Maximum (255)
    0x75, 0x08,       // Report Size (8)
    0x95, 0x01,       // Report Count (1)
    0x06, 0x00, 0xFF, // Usage Page (Vendor Defined 0xFF00)
    0x09, 0x01,       // Usage (0x01)
    0x91, 0x00,       // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x11, // Report ID (17)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x12, // Report ID (18)
    0x95, 0x02, // Report Count (2)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x13, // Report ID (19)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x14, // Report ID (20)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x15, // Report ID (21)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x16, // Report ID (22)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x17, // Report ID (23)
    0x95, 0x06, // Report Count (6)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x18, // Report ID (24)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x19, // Report ID (25)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x1A, // Report ID (26)
    0x95, 0x01, // Report Count (1)
    0x09, 0x01, // Usage (0x01)
    0x91, 0x00, // Output (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)

    0x85, 0x20, // Report ID (32)
    0x95, 0x06, // Report Count (6)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x21, // Report ID (33)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x22, // Report ID (34)
    0x95, 0x04, // Report Count (4)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x30, // Report ID (48)
    0x95, 0x02, // Report Count (2)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x31, // Report ID (49)
    0x95, 0x05, // Report Count (5)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x32, // Report ID (50)
    0x95, 0x0A, // Report Count (10)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x33, // Report ID (51)
    0x95, 0x11, // Report Count (17)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x34, // Report ID (52)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x35, // Report ID (53)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x36, // Report ID (54)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x37, // Report ID (55)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x3D, // Report ID (61)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x3E, // Report ID (62)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x85, 0x3F, // Report ID (63)
    0x95, 0x15, // Report Count (21)
    0x09, 0x01, // Usage (0x01)
    0x81, 0x00, // Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0xC0,       // End Collection
};
// clang-format on

// clang-format off
static u8 ipl_command[] = {
    0x05, 0x00, 0x9A, 0x0E, 0x00, 0x01, 0x00, 0x00, 0x00,
};

static u8 patch_binary[] = {
    0x70, 0x99, 0x08, 0x00, // address (little-endian)
    0xB4, 0x00, 0x00, 0x00, // size (little-endian)

    // patch data
    0x88, 0x43, 0xD1, 0x07,
    0x09, 0x0C, 0x08, 0x43,
    0xA0, 0x62, 0x19, 0x23,
    0xDB, 0x01, 0x33, 0x80,
    0x7C, 0xF7, 0x88, 0xF8,
    0x28, 0x76, 0x80, 0xF7,
    0x17, 0xFF, 0x43, 0x78,
    0xEB, 0x70, 0x19, 0x23,
    0xDB, 0x01, 0x33, 0x87,
    0x7C, 0xF7, 0xBC, 0xFB,
    0x0B, 0x60, 0xA3, 0x7B,
    0x01, 0x49, 0x0B, 0x60,
    0x90, 0xF7, 0x96, 0xFB,
    0xD8, 0x1D, 0x08, 0x00,
    0x00, 0xF0, 0x04, 0xF8,
    0x00, 0x23, 0x79, 0xF7,
    0xE3, 0xFA, 0x00, 0x00,
    0x00, 0xB5, 0x00, 0x23,
    0x11, 0x49, 0x0B, 0x60,
    0x1D, 0x21, 0xC9, 0x03,
    0x0B, 0x60, 0x7D, 0x20,
    0x80, 0x01, 0x01, 0x38,
    0xFD, 0xD1, 0x0E, 0x4B,
    0x0E, 0x4A, 0x13, 0x60,
    0x47, 0x20, 0x00, 0x21,
    0x96, 0xF7, 0x96, 0xFF,
    0x46, 0x20, 0x00, 0x21,
    0x96, 0xF7, 0x92, 0xFF,
    0x0A, 0x4A, 0x13, 0x68,
    0x0A, 0x48, 0x03, 0x40,
    0x13, 0x60, 0x0A, 0x4A,
    0x13, 0x68, 0x0A, 0x48,
    0x03, 0x40, 0x13, 0x60,
    0x09, 0x4A, 0x13, 0x68,
    0x09, 0x48, 0x03, 0x40,
    0x13, 0x60, 0x00, 0xBD,
    0x24, 0x80, 0x0E, 0x00,
    0x81, 0x03, 0x0F, 0xFE,
    0x5C, 0x00, 0x0F, 0x00,
    0x60, 0xFC, 0x0E, 0x00,
    0xFE, 0xFF, 0x00, 0x00,
    0xFC, 0xFC, 0x0E, 0x00,
    0xFF, 0x9F, 0x00, 0x00,
    0x30, 0xFC, 0x0E, 0x00,
    0x7F, 0xFF, 0x00, 0x00,
};

static WUDPatchList patch_install = {
    7,
    {
        {0x20, 0xBC, 0x65, 0x01, 0x00, 0x84, 0x42, 0x09, 0xD2, 0x84, 0x42, 0x09, 0xD1},
        {0x21, 0x84, 0x5A, 0x00, 0x00, 0x83, 0xF0, 0x74, 0xFF, 0x09, 0x0C, 0x08, 0x43},
        {0x22, 0x00, 0x61, 0x00, 0x00, 0x83, 0xF0, 0x40, 0xFC, 0x00, 0x00, 0x00, 0x00},
        {0x23, 0xCC, 0x9F, 0x01, 0x00, 0x6F, 0xF0, 0xE4, 0xFC, 0x03, 0x28, 0x7D, 0xD1},
        {0x24, 0x3C, 0x62, 0x01, 0x00, 0x28, 0x20, 0x00, 0xE0, 0x60, 0x8D, 0x23, 0x68},
        {0x25, 0x04, 0x12, 0x01, 0x00, 0x20, 0x1C, 0x20, 0x1C, 0x24, 0xE0, 0xB0, 0x21},
        {0x26, 0x74, 0x2F, 0x00, 0x00, 0x86, 0xF0, 0x18, 0xFD, 0x21, 0x4F, 0x3B, 0x60},
    }
};

static u8 clear_command[] = {
    0x30, 0x36, 0x08, 0x00, // address (little-endian)

    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
// clang-format on

BOOL WUDiIsWBCEnabled(void) {
    return _wbcEnabled;
}

void* App_MEMalloc(u32 size) {
    return _wcb.allocFunc(size);
}

BOOL App_MEMfree(void* pBlock) {
    return _wcb.freeFunc(pBlock);
}

static void ReverseAddr(BD_ADDR_PTR pDst, BD_ADDR src) {
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < BD_ADDR_LEN; i++) {
        pDst[i] = src[BD_ADDR_LEN - 1 - i];
    }

    OSRestoreInterrupts(enabled);
}

static u32 WUDiCalcCheckSum(u32 seed, const void* pBuffer, u32 size) {
    const u16* pData = pBuffer;
    u16 sum = seed >> 16;
    u16 inv = seed;
    u32 i;

    for (i = 0; i < size / sizeof(u16); i++) {
        sum += *pData;
        inv += ~*pData;
        pData++;
    }

    return sum << 16 | inv;
}

static void WUDiSetWBCInfo(BD_ADDR_PTR pAddr, u8* pLinkKey, void* pName) {
    if (pAddr) {
        memcpy(_wbcInfo.devAddr, pAddr, BD_ADDR_LEN);
    }

    if (pLinkKey) {
        memcpy(_wbcInfo.linkKey, pLinkKey, LINK_KEY_LEN);
    }

    if (pName) {
        memcpy(_wbcInfo.devName, pName, sizeof(_wbcInfo.devName));
    }
}

static void WUDiUpdateWBCCheckSum(void) {
    u32 checkSum = WUDiCalcCheckSum(_wbcCheckSum, &_wbcInfo, offsetof(WUDWBCInfo, checkSum));
    memcpy(&_wbcInfo.checkSum, &checkSum, sizeof(checkSum));
}

static WUDDevInfo* WUDiFindWBC(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo = NULL;
    WUDDevInfoList* pIt;
    BOOL enabled = OSDisableInterrupts();

    for (pIt = p->stdListHead; pIt != NULL; pIt = pIt->next) {
        if (WUD_DEV_NAME_IS_WBC(pIt->devInfo->conf.devName)) {
            pInfo = pIt->devInfo;
        }
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
}

static void SyncFlushCallback(u32 status) {
    WUDControlBlock* p = &_wcb;

    if (p->syncState == WUD_STATE_SYNC_START) {
        return;
    }

    if (status == SC_STATUS_OK) {
        p->syncState = WUD_STATE_SYNC_COMPLETE;
    } else {
        p->syncState = WUD_STATE_SYNC_ERROR;
    }
}

static u8 WUDiIsSyncDisabled(void) {
    WUDControlBlock* p = &_wcb;
    int i;
    WUDDevInfo* pInfo;

    WUDSetVisibility(FALSE, FALSE);

    if (p->syncLoopNum == 0) {
        return WUD_STATE_SYNC_DONE;
    }

    if (WUDiGetLinkNum() == WUD_MAX_CHANNELS && WUDiGetConnNumber() == WUD_MAX_CHANNELS) {
        return WUD_STATE_SYNC_DONE;
    }

    if (p->syncSkipChecks) {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++) {
            pInfo = WUDiGetDevInfoIndex(i);

            if (pInfo->status == 9) {
                WUDSetSniffMode(pInfo->devAddr, 0);
                return WUD_STATE_SYNC_PREPARE_SEARCH;
            }
        }
    }

    if (p->syncLoopNum > 0) {
        p->syncLoopNum--;
    }

    p->searchWait = 50;
    return WUD_STATE_SYNC_WAIT_FOR_START_SEARCH;
}

static u8 WUDiWaitForStartSearch(void) {
    WUDControlBlock* p = &_wcb;

    if (p->syncLoopNum == 0) {
        return WUD_STATE_SYNC_DONE;
    }

    if (WUDiGetLinkNum() == WUD_MAX_CHANNELS && WUDiGetConnNumber() == WUD_MAX_CHANNELS) {
        return WUD_STATE_SYNC_DONE;
    }

    if (--p->searchWait < 0) {
        return WUD_STATE_SYNC_START_SEARCH;
    }

    return WUD_STATE_SYNC_WAIT_FOR_START_SEARCH;
}

static void ClearDiscoverResult(void) {
    _discNumResps = 0;
    memset(&_discResp, 0, sizeof(WUDDiscResp));
}

static u8 WUDiStartSearch(void) {
    WUDControlBlock* p = &_wcb;
    tBTA_DM_INQ dm_inq;

    dm_inq.mode = BTM_LIMITED_INQUIRY;
    dm_inq.max_resps = 1;
    dm_inq.report_dup = FALSE;

    if (p->syncSkipChecks) {
        dm_inq.duration = 5 - 2;
    } else if (p->syncType == WUD_SYNC_TYPE_STANDARD) {
        dm_inq.duration = WUDiGetLinkNum() == WUD_MAX_CHANNELS - 1 ? 10 : 5;
        dm_inq.duration -= p->syncLoopNum;
    } else {
        dm_inq.duration = WUDiGetLinkNum() == WUD_MAX_CHANNELS - 1 ? 10 - 2 : 5 - 2;
    }

    ClearDiscoverResult();
    BTA_DmSearch(&dm_inq, 0, &WUDSearchCallback);

    return WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT;
}

static u8 WUDiWaitForSearchResult(void) {
    if (WUDiGetLinkNum() == WUD_MAX_CHANNELS && WUDiGetConnNumber() == WUD_MAX_CHANNELS) {
        BTA_DmSearchCancel();
        return WUD_STATE_SYNC_CANCEL_SEARCH;
    }

    return WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT;
}

static void WUDiStartIncomingConnection(void) {
    _wcb.incomingWait = WUDiGetLinkNum() == WUD_MAX_CHANNELS - 1 ? 200 : 100;
    WUDSetVisibility(FALSE, TRUE);
}

static u8 WUDiNextStepBySearchResult(void) {
    u8 nextState = WUD_STATE_SYNC_PREPARE_SEARCH;

    if (_discNumResps > 0) {
        if (WUD_DEV_NAME_IS_CNT(_discResp.devName)) {
            nextState = WUD_STATE_SYNC_IS_EXISTED_DEVICE;
        }

        if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(_discResp.devName)) {
            nextState = WUD_STATE_SYNC_IS_EXISTED_DEVICE;
        }

        if (_discRssi < _wcb.syncRssi) {
            nextState = WUD_STATE_SYNC_PREPARE_SEARCH;
        }
    }

    if (_wcb.syncType == WUD_SYNC_TYPE_STANDARD && nextState == WUD_STATE_SYNC_PREPARE_SEARCH) {
        nextState = WUD_STATE_SYNC_WAIT_FOR_INCOMING;
        WUDiStartIncomingConnection();
    }

    return nextState;
}

static u8 WUDiWaitForIncomingConnection(void) {
    u8 nextState = WUD_STATE_SYNC_WAIT_FOR_INCOMING;

    if (WUDiGetLinkNum() == WUD_MAX_CHANNELS && WUDiGetConnNumber() == WUD_MAX_CHANNELS) {
        nextState = WUD_STATE_SYNC_DONE;
    }

    if (--_wcb.incomingWait < 0) {
        nextState = WUD_STATE_SYNC_PREPARE_SEARCH;
    }

    return nextState;
}

static u8 WUDiCheckDeviceDataBase(void) {
    WUDDevInfo* pInfo;
    WUDSyncState nextState = WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;

    pInfo = WUDiGetDevInfo(_discResp.devAddr);

    if (pInfo != NULL) {
        memcpy(&_work, pInfo, sizeof(WUDDevInfo));
        nextState = WUD_STATE_SYNC_PREPARE_FOR_EXISTED_DEVICE;
    }

    return nextState;
}

static u8 WUDiExistedDevice(void) {
    WUDDevInfo* pWork = &_work;

    pWork->status = 1;

    switch (pWork->sync_type) {
    case 0:
    case 2:
    case 4:
    case 5: {
        if (_wcb.syncType == WUD_SYNC_TYPE_STANDARD) {
            WUDiMoveBottomStdDevInfoPtr(pWork);
            WUDiRemoveDevice(pWork->devAddr);
            return WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;
        } else {
            pWork->sync_type = 4;
        }

        break;
    }

    case 1:
    case 3: {
        WUDiMoveBottomSmpDevInfoPtr(pWork);
        WUDiRemoveDevice(_wcb.smpListTail->devInfo->devAddr);
        return WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE;
    }
    }

    return WUD_STATE_SYNC_TRY_CONNECT;
}

static u8 WUDiUnknownDevice(void) {
    WUDDevInfo* pWork = &_work;

    pWork->status = 1;
    pWork->sync_type = _wcb.syncType == WUD_SYNC_TYPE_STANDARD ? 0 : 1;

    WUD_BDCPY(pWork->devAddr, _discResp.devAddr);
    memcpy(pWork->conf.devName, _discResp.devName, sizeof(_discResp.devName));
    memset(pWork->linkKey, 0, LINK_KEY_LEN);

    return WUD_STATE_SYNC_TRY_CONNECT;
}

static u8 WUDiTryConnecting(void) {
    u8 nextState = WUD_STATE_SYNC_ERROR;
    WUDDevInfo* pInfo;

    if (WUD_DEV_NAME_IS_CNT(_discResp.devName)) {
        _work.status = 2;
        BTA_HhOpen(_work.devAddr, BTA_HH_PROTO_RPT_MODE, BTA_SEC_AUTHENTICATE);
        nextState = WUD_STATE_SYNC_6;
    }

    if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(_discResp.devName)) {
        pInfo = WUDiFindWBC();

        if (pInfo != NULL) {
            if (pInfo->status > 1) {
                return nextState;
            }

            // Only one balance board is kept, so a new one replaces it
            if (WUD_BDCMP(_discResp.devAddr, pInfo->devAddr) != 0) {
                WUDiMoveBottomStdDevInfoPtr(pInfo);
                WUDiRemoveDevice(pInfo->devAddr);
            }
        }

        _work.status = 2;
        BTA_HhOpen(_work.devAddr, BTA_HH_PROTO_RPT_MODE, BTA_SEC_AUTHENTICATE);
        nextState = WUD_STATE_SYNC_6;
    }

    return nextState;
}

static int WUDiSetPinCode(BD_ADDR addr) {
    BD_ADDR pin;
    BD_ADDR_PTR pAddr;

    pAddr = _wcb.syncType == WUD_SYNC_TYPE_STANDARD ? _wcb.hostAddr : addr;

    if (_work.sync_type == 4) {
        WUDiRemoveDevice(_work.devAddr);
        btm_remove_acl(_work.devAddr);
    }

    _work.UNK_0x5A = 1;

    ReverseAddr(pin, pAddr);
    BTA_DmPinReply(addr, TRUE, BD_ADDR_LEN, pin);

    return 0;
}

static BOOL WUDiIsLinkKeyCmdBusy(void) {
    return _wcb.linkKeyState != WUD_STATE_LINK_KEY_START ? TRUE : FALSE;
}

static BOOL WUDiIsScBusy(void) {
    return SCCheckStatus() == SC_STATUS_BUSY;
}

static u8 WUDiVirginSimpleSync(void) {
    WUDDevInfo* pInfo;

    if (WUDiGetDevSmpNumber() == WUD_MAX_DEV_ENTRY_FOR_SMP) {
        WUDiRemoveDevice(_wcb.smpListTail->devInfo->devAddr);
    }

    pInfo = WUDiGetNewDevInfo();

    if (pInfo == NULL) {
        return WUD_STATE_SYNC_ERROR;
    }

    if (pInfo->status != 0) {
        return WUD_STATE_SYNC_ERROR;
    }

    memcpy(pInfo, &_work, sizeof(WUDDevInfo));

    WUDiRegisterDevice(pInfo->devAddr);
    WUDiMoveTopSmpDevInfoPtr(pInfo);
    WUDiSetDevAddrForHandle(pInfo->devHandle, pInfo->devAddr);

    return WUD_STATE_SYNC_COMPLETE;
}

static u8 WUDiVirginStandardSync(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;

    if (_wbcEnabled && WUD_DEV_NAME_IS_CNT(_work.conf.devName)) {
        pInfo = WUDiFindWBC();

        // The balance board sits at the bottom of the list, so drop the device above it instead
        if (pInfo != NULL && WUDiGetDevNumber() == WUD_MAX_DEV_ENTRY_FOR_STD) {
            pInfo = p->stdListTail->prev->devInfo;
            WUDiMoveBottomStdDevInfoPtr(pInfo);
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }

    if (WUDiGetDevNumber() == WUD_MAX_DEV_ENTRY_FOR_STD) {
        WUDiRemoveDevice(_wcb.stdListTail->devInfo->devAddr);
    }

    pInfo = WUDiGetNewDevInfo();

    if (pInfo == NULL) {
        return WUD_STATE_SYNC_ERROR;
    }

    if (pInfo->status != 0) {
        return WUD_STATE_SYNC_ERROR;
    }

    memcpy(pInfo, &_work, sizeof(WUDDevInfo));

    WUDiRegisterDevice(pInfo->devAddr);
    WUDiMoveTopStdDevInfoPtr(pInfo);

    if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(pInfo->conf.devName)) {
        WUDiMoveTopOfUnusedStdDevice(pInfo);

        memset(&_scArray.info[WUD_WBC_ENTRY], 0, sizeof(SCBtDeviceInfoSingle));
        WUD_BDCPY(_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].addr, pInfo->devAddr);
        memcpy(&_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info, &pInfo->conf, sizeof(SCDevInfo));
        memcpy(_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info.at_0x14, pInfo->linkKey, LINK_KEY_LEN);

        WUDiSetWBCInfo(pInfo->devAddr, pInfo->linkKey, &pInfo->conf);
        WUDiUpdateWBCCheckSum();
    }

    WUDiSetDevAddrForHandle(pInfo->devHandle, pInfo->devAddr);

    return WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
}

static u8 WUDiChangeSimpleToStandard(void) {
    WUDiMoveBottomSmpDevInfoPtr(&_work);
    WUDiRemoveDevice(_wcb.smpListTail->devInfo->devAddr);
    return WUDiVirginStandardSync();
}

static u8 WUDiRegisterSyncDevice(void) {
    u8 nextState;

    switch (_work.sync_type) {
    case 1: {
        nextState = WUD_STATE_SYNC_VIRGIN_SIMPLE;
        break;
    }

    case 0: {
        nextState = WUD_STATE_SYNC_VIRGIN_STANDARD;
        break;
    }

    case 5: {
        nextState = WUD_STATE_SYNC_CHANGE_SIMPLE_TO_STANDARD;
        break;
    }

    case 3: {
        nextState = WUD_STATE_SYNC_COMPLETE;
        break;
    }

    case 4: {
        nextState = WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
        break;
    }

    case 2: {
        nextState = WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
        break;
    }

    default: {
        // UB
        break;
    }
    }

    return nextState;
}

static u8 WUDiStoredLinkKey(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;

    if (WUDiIsLinkKeyCmdBusy()) {
        return WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM;
    }

    if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(_work.conf.devName)) {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }

    pInfo = WUDiGetDevInfo(_work.devAddr);
    p->linkKeyState = WUD_STATE_LINK_KEY_WRITING;
    BTM_WriteStoredLinkKey(1, &pInfo->devAddr, &pInfo->linkKey, WUDStoredLinkKeyCallback);

    return WUD_STATE_SYNC_WAIT_FOR_STORING;
}

static u8 WUDiWaitFinishStoring(void) {
    if (!WUDiIsLinkKeyCmdBusy()) {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }

    return WUD_STATE_SYNC_WAIT_FOR_STORING;
}

static u8 WUDiSaveDeviceToNand(void) {
    WUDDevInfoList* pIt;
    u8 nextState;
    u8 i;

    if (WUDiIsScBusy()) {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }

    memset(_scArray.regist, 0, sizeof(_scArray.regist));
    _scArray.num = WUDiGetDevNumber();

    i = 0;
    for (pIt = _wcb.stdListHead; pIt != NULL; pIt = pIt->next) {
        WUD_BDCPY(_scArray.regist[i].addr, pIt->devInfo->devAddr);
        memcpy(&_scArray.regist[i].info, &pIt->devInfo->conf, sizeof(SCDevInfo));
        i++;
    }

    if (!SCSetBtDeviceInfoArray(&_scArray)) {
        return WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND;
    }

    nextState = WUD_STATE_SYNC_SC_FLUSH;

    if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(_work.conf.devName) && SCGetProductGameRegion() == 0) {
        nextState = WUD_STATE_SYNC_WBC_OPEN;
    }

    return nextState;
}

static void WUDiSaveFlush(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();
    p->syncState = WUD_STATE_SYNC_13;
    OSRestoreInterrupts(enabled);

    SCFlushAsync(SyncFlushCallback);
}

static u8 WUDiWaitFinishReading(void) {
    u8 nextState = WUD_STATE_SYNC_WAIT_FOR_READING;

    if (!WUDiIsLinkKeyCmdBusy()) {
        nextState = WUD_STATE_SYNC_VIRGIN_STANDARD;
        WUDiRemoveDevice(_wcb.pairAddr);
    }

    return nextState;
}

static u8 WUDiSyncComplete(void) {
    _wcb.syncedNum++;

    memset(&_work, 0, sizeof(WUDDevInfo));

    return _wcb.syncType == WUD_SYNC_TYPE_STANDARD ? WUD_STATE_SYNC_DONE : WUD_STATE_SYNC_PREPARE_SEARCH;
}

static u8 WUDiSyncError(void) {
    memset(&_work, 0, sizeof(WUDDevInfo));

    return _wcb.syncType == WUD_SYNC_TYPE_STANDARD ? WUD_STATE_SYNC_DONE : WUD_STATE_SYNC_PREPARE_SEARCH;
}

static void WBCOpenCallback(s32 result, NANDCommandBlock* pBlock) {
#pragma unused(pBlock)

    if (_wcb.syncState != WUD_STATE_SYNC_START) {
        _wcb.syncState = result == NAND_RESULT_OK ? WUD_STATE_SYNC_WBC_SEEK : WUD_STATE_SYNC_SC_FLUSH;
    }

    if (_wcb.deleteState != WUD_STATE_DELETE_START) {
        _wcb.deleteState = result == NAND_RESULT_OK ? WUD_STATE_DELETE_WBC_SEEK : WUD_STATE_DELETE_CLEANUP_SETTING;
    }

    _nandBusy = FALSE;
}

static void WBCSeekCallback(s32 result, NANDCommandBlock* pBlock) {
#pragma unused(pBlock)

    if (_wcb.syncState != WUD_STATE_SYNC_START) {
        _wcb.syncState = result == WUD_WBC_INFO_OFFSET ? WUD_STATE_SYNC_WBC_WRITE : WUD_STATE_SYNC_SC_FLUSH;
    }

    if (_wcb.deleteState != WUD_STATE_DELETE_START) {
        _wcb.deleteState = result == WUD_WBC_INFO_OFFSET ? WUD_STATE_DELETE_WBC_WRITE : WUD_STATE_DELETE_CLEANUP_SETTING;
    }

    _nandBusy = FALSE;
}

static void WBCWriteCallback(s32 result, NANDCommandBlock* pBlock) {
#pragma unused(pBlock)

    if (_wcb.syncState != WUD_STATE_SYNC_START) {
        _wcb.syncState = result == WUD_WBC_INFO_SIZE ? WUD_STATE_SYNC_WBC_CLOSE : WUD_STATE_SYNC_SC_FLUSH;
    }

    if (_wcb.deleteState != WUD_STATE_DELETE_START) {
        _wcb.deleteState = result == WUD_WBC_INFO_SIZE ? WUD_STATE_DELETE_WBC_CLOSE : WUD_STATE_DELETE_CLEANUP_SETTING;
    }

    _nandBusy = FALSE;
}

static void WBCCloseCallback(s32 result, NANDCommandBlock* pBlock) {
#pragma unused(result)
#pragma unused(pBlock)

    if (_wcb.syncState != WUD_STATE_SYNC_START) {
        _wcb.syncState = WUD_STATE_SYNC_SC_FLUSH;
    }

    if (_wcb.deleteState != WUD_STATE_DELETE_START) {
        _wcb.deleteState = WUD_STATE_DELETE_CLEANUP_SETTING;
    }

    _nandBusy = FALSE;
}

static void WUDiOpenWBCFile(void) {
    const char* path = WUD_WBC_FILE_PATH;

    if (!_nandBusy) {
        _nandBusy = TRUE;
        NANDOpenAsync(path, &_wbcFile, NAND_ACCESS_WRITE, WBCOpenCallback, &_wbcBlock);
    }
}

static void WUDiSeekWBCFile(void) {
    if (!_nandBusy) {
        _nandBusy = TRUE;
        NANDSeekAsync(&_wbcFile, WUD_WBC_INFO_OFFSET, 0, WBCSeekCallback, &_wbcBlock);
    }
}

static void WUDiWriteWBCFile(void) {
    if (!_nandBusy) {
        _nandBusy = TRUE;
        NANDWriteAsync(&_wbcFile, &_wbcInfo, WUD_WBC_INFO_SIZE, WBCWriteCallback, &_wbcBlock);
    }
}

static void WUDiCloseWBCFile(void) {
    if (!_nandBusy) {
        _nandBusy = TRUE;
        NANDCloseAsync(&_wbcFile, WBCCloseCallback, &_wbcBlock);
    }
}

static u8 WUDiSyncDone(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    int i;
    WUDSyncDeviceCallback pSyncCallback;

    if (p->syncSkipChecks) {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++) {
            pInfo = WUDiGetDevInfoIndex(i);

            if (pInfo->status == 8) {
                WUDSetSniffMode(pInfo->devAddr, 8);
                return WUD_STATE_SYNC_DONE;
            }
        }
    }

    OSCancelAlarm(&p->alarm);

    if (!_hideAfterSync) {
        WUDSetVisibility(FALSE, TRUE);
    }

    pSyncCallback = p->syncType == WUD_SYNC_TYPE_STANDARD ? p->syncStdCB : p->syncSmpCB;

    if (pSyncCallback != NULL) {
        pSyncCallback(WUD_RESULT_SYNC_DONE, p->syncedNum);
    }

    return WUD_STATE_SYNC_START;
}

static void SyncHandler(void) {
    WUDControlBlock* p = &_wcb;

    switch (p->syncState) {
    case WUD_STATE_SYNC_PREPARE_SEARCH: {
        p->syncState = WUDiIsSyncDisabled();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_START_SEARCH: {
        p->syncState = WUDiWaitForStartSearch();
        break;
    }

    case WUD_STATE_SYNC_START_SEARCH: {
        p->syncState = WUDiStartSearch();
        break;
    }

    case WUD_STATE_SYNC_CHECK_SEARCH_RESULT: {
        p->syncState = WUDiNextStepBySearchResult();
        break;
    }

    case WUD_STATE_SYNC_IS_EXISTED_DEVICE: {
        p->syncState = WUDiCheckDeviceDataBase();
        break;
    }

    case WUD_STATE_SYNC_PREPARE_FOR_EXISTED_DEVICE: {
        p->syncState = WUDiExistedDevice();
        break;
    }

    case WUD_STATE_SYNC_PREPARE_FOR_UNKNOWN_DEVICE: {
        p->syncState = WUDiUnknownDevice();
        break;
    }

    case WUD_STATE_SYNC_TRY_CONNECT: {
        p->syncState = WUDiTryConnecting();
        break;
    }

    case WUD_STATE_SYNC_REGISTER_DEVICE: {
        p->syncState = WUDiRegisterSyncDevice();
        break;
    }

    case WUD_STATE_SYNC_VIRGIN_SIMPLE: {
        p->syncState = WUDiVirginSimpleSync();
        break;
    }

    case WUD_STATE_SYNC_VIRGIN_STANDARD: {
        p->syncState = WUDiVirginStandardSync();
        break;
    }

    case WUD_STATE_SYNC_CHANGE_SIMPLE_TO_STANDARD: {
        p->syncState = WUDiChangeSimpleToStandard();
        break;
    }

    case WUD_STATE_SYNC_STORED_LINK_KEY_TO_EEPROM: {
        p->syncState = WUDiStoredLinkKey();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_STORING: {
        p->syncState = WUDiWaitFinishStoring();
        break;
    }

    case WUD_STATE_SYNC_STORED_DEV_INFO_TO_NAND: {
        p->syncState = WUDiSaveDeviceToNand();
        break;
    }

    case WUD_STATE_SYNC_SC_FLUSH: {
        WUDiSaveFlush();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_READING: {
        p->syncState = WUDiWaitFinishReading();
        break;
    }

    case WUD_STATE_SYNC_COMPLETE: {
        p->syncState = WUDiSyncComplete();
        break;
    }

    case WUD_STATE_SYNC_ERROR: {
        p->syncState = WUDiSyncError();
        break;
    }

    case WUD_STATE_SYNC_DONE: {
        p->syncState = WUDiSyncDone();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT: {
        p->syncState = WUDiWaitForSearchResult();
        break;
    }

    case WUD_STATE_SYNC_WAIT_FOR_INCOMING: {
        p->syncState = WUDiWaitForIncomingConnection();
        break;
    }

    case WUD_STATE_SYNC_WBC_OPEN: {
        WUDiOpenWBCFile();
        break;
    }

    case WUD_STATE_SYNC_WBC_SEEK: {
        WUDiSeekWBCFile();
        break;
    }

    case WUD_STATE_SYNC_WBC_WRITE: {
        WUDiWriteWBCFile();
        break;
    }

    case WUD_STATE_SYNC_WBC_CLOSE: {
        WUDiCloseWBCFile();
        break;
    }

    case WUD_STATE_SYNC_6:
    case WUD_STATE_SYNC_13:
    case WUD_STATE_SYNC_CANCEL_SEARCH: {
        break;
    }
    }
}

static void SyncHandler0(OSAlarm* pAlarm, OSContext* pContext) {
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)SyncHandler, (u32)__WUDHandlerStack + sizeof(__WUDHandlerStack));
}

static void DeleteFlushCallback(u32 status) {
#pragma unused(status)

    if (_wcb.deleteState != WUD_STATE_DELETE_START) {
        _wcb.deleteState = WUD_STATE_DELETE_DONE;
    }
}

static WUDDeleteState WUDiDisallowIncoming(void) {
    BTA_DmSetVisibility(FALSE, FALSE);
    return WUD_STATE_DELETE_DISCONNECT_ALL;
}

static WUDDeleteState WUDiTerminateDevice(void) {
    int i;
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        pInfo = &p->stdDevs[i];

        if (pInfo->status > 1) {
            btm_remove_acl(pInfo->devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        pInfo = &p->smpDevs[i];

        if (pInfo->status > 1) {
            btm_remove_acl(pInfo->devAddr);
        }
    }

    return WUD_STATE_DELETE_CLEANUP_DATABASE;
}

static WUDDeleteState WUDiDeleteDevice(void) {
    int i;
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;

    if (WUDiGetLinkNum() > 0) {
        return WUD_STATE_DELETE_CLEANUP_DATABASE;
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        pInfo = &p->stdDevs[i];

        if (pInfo->status == 1) {
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        pInfo = &p->smpDevs[i];

        if (pInfo->status == 1) {
            WUDiRemoveDevice(pInfo->devAddr);
        }
    }

    if (_wbcEnabled) {
        if (SCGetProductGameRegion() == 0) {
            LINK_KEY linkKey = {0};

            WUDiSetWBCInfo(NULL, linkKey, NULL);
            WUDiUpdateWBCCheckSum();
            return WUD_STATE_DELETE_WBC_OPEN;
        }

        return WUD_STATE_DELETE_CLEANUP_SETTING;
    }

    return WUD_STATE_DELETE_CLEANUP_SETTING;
}

static void WUDiCleanUp(void) {
    WUDControlBlock* p = &_wcb;
    BOOL success = FALSE;

    if (SCCheckStatus() == SC_STATUS_BUSY) {
        return;
    }

    memset(&_scArray, 0, sizeof(SCBtDeviceInfoArray));
    memset(&_scCmpArray, 0, sizeof(SCBtCmpDevInfoArray));

    success |= SCSetBtDeviceInfoArray(&_scArray);
    success |= SCSetBtCmpDevInfoArray(&_scCmpArray);

    if (success) {
        p->deleteState = WUD_STATE_DELETE_6;
        SCFlushAsync(DeleteFlushCallback);
    } else {
        p->deleteState = WUD_STATE_DELETE_DONE;
    }
}

static WUDDeleteState WUDiDeleteAllComplete(void) {
    WUDControlBlock* p = &_wcb;

    WUDSetVisibility(FALSE, WUDGetConnectable());

    OSCancelAlarm(&p->alarm);
    p->deleteState = WUD_STATE_DELETE_START;

    if (p->clearDevCB != NULL) {
        p->clearDevCB(WUD_RESULT_DELETE_COMPLETE);
    }

    return WUD_STATE_DELETE_START;
}

static void DeleteAllHandler(void) {
    WUDControlBlock* p = &_wcb;

    p->syncState = WUD_STATE_SYNC_START;

    switch (p->deleteState) {
    case WUD_STATE_DELETE_DISALLOW_INCOMING: {
        p->deleteState = WUDiDisallowIncoming();
        break;
    }

    case WUD_STATE_DELETE_DISCONNECT_ALL: {
        p->deleteState = WUDiTerminateDevice();
        break;
    }

    case WUD_STATE_DELETE_CLEANUP_DATABASE: {
        p->deleteState = WUDiDeleteDevice();
        break;
    }

    case WUD_STATE_DELETE_CLEANUP_SETTING: {
        WUDiCleanUp();
        break;
    }

    case WUD_STATE_DELETE_DONE: {
        p->deleteState = WUDiDeleteAllComplete();
        break;
    }

    case WUD_STATE_DELETE_WBC_OPEN: {
        WUDiOpenWBCFile();
        break;
    }

    case WUD_STATE_DELETE_WBC_SEEK: {
        WUDiSeekWBCFile();
        break;
    }

    case WUD_STATE_DELETE_WBC_WRITE: {
        WUDiWriteWBCFile();
        break;
    }

    case WUD_STATE_DELETE_WBC_CLOSE: {
        WUDiCloseWBCFile();
        break;
    }

    case WUD_STATE_DELETE_7: {
        break;
    }
    }
}

static void DeleteAllHandler0(OSAlarm* pAlarm, OSContext* pContext) {
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)DeleteAllHandler, (u32)__WUDHandlerStack + sizeof(__WUDHandlerStack));
}

static WUDStackState WUDiCheckRegisteredDeviceInfo(void) {
    WUDControlBlock* p = &_wcb;

    // Set by BTA_HH_ENABLE_EVT
    if (p->hhFlags == 1) {
        p->linkKeyState = WUD_STATE_LINK_KEY_READING;
        BTM_ReadStoredLinkKey(NULL, WUDStoredLinkKeyCallback);
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
}

static WUDStackState WUDiClearUnregisteredDevice(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    int i;

    if (p->linkKeyState == WUD_STATE_LINK_KEY_START) {
        for (i = 0; i < WUD_MAX_DEV_ENTRY; i++) {
            pInfo = WUDiGetDevInfoIndex(i);
            if (pInfo->status == 0) {
                continue;
            }

            if (pInfo->UNK_0x5C == 1) {
                p->linkKeyState = WUD_STATE_LINK_KEY_DELETING;
                BTM_DeleteStoredLinkKey(pInfo->devAddr, WUDStoredLinkKeyCallback);

                pInfo->UNK_0x5C = 0;
                return WUD_STATE_STACK_CHECK_DEVICE_INFO;
            }

            if (pInfo->UNK_0x5C != 3) {
                WUDiRemoveDevInfo(pInfo->devAddr);
            }
        }

        return WUD_STATE_STACK_DONE;
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
}

static WUDStackState WUDiStackSetupComplete(void) {
    WUDControlBlock* p = &_wcb;

    if (p->linkKeyState == WUD_STATE_LINK_KEY_START) {
        OSCancelAlarm(&p->alarm);
        WUDiGetFirmwareVersion();
        return WUD_STATE_STACK_INITIALIZED;
    }

    return WUD_STATE_STACK_CHECK_DEVICE_INFO;
}

static void EnableStackHandler(void) {
    WUDControlBlock* p = &_wcb;

    switch (p->stackState) {
    case WUD_STATE_STACK_GET_STORED_LINK_KEY: {
        p->stackState = WUDiCheckRegisteredDeviceInfo();
        break;
    }

    case WUD_STATE_STACK_CHECK_DEVICE_INFO: {
        p->stackState = WUDiClearUnregisteredDevice();
        break;
    }

    case WUD_STATE_STACK_DONE: {
        p->stackState = WUDiStackSetupComplete();
        break;
    }
    }
}

static void EnableStackHandler0(OSAlarm* pAlarm, OSContext* pContext) {
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)EnableStackHandler, (u32)__WUDHandlerStack + sizeof(__WUDHandlerStack));
}

static void InitFlushCallback(u32 status) {
#pragma unused(status)

    _wcb.initState = WUD_STATE_INIT_DONE;
}

static WUDInitState WUDiWaitDeviceUp(void) {
    WUDControlBlock* p = &_wcb;
    WUDInitState nextState = WUD_STATE_INIT_WAIT_FOR_INITIALIZATION;

    p->initWait--;

    if (BTA_DmIsDeviceUp()) {
        nextState = WUD_STATE_INIT_WAIT_FOR_SC;
    }

    return nextState;
}

static WUDInitState WUDiWaitSCSetup(void) {
    WUDInitState nextState = WUD_STATE_INIT_WAIT_FOR_SC;

    // Leave the hardware half a second after boot before going on
    if ((s32)(500 - OSTicksToMilliseconds(((u32)__OSGetSystemTime() - (u32)__OSStartTime))) < 0) {
        if (SCCheckStatus() != SC_STATUS_BUSY) {
            WUDiInitDevice();
            nextState = WUD_STATE_INIT_GET_DEV_INFO;

            if (_wbcEnabled && SCGetProductGameRegion() == 0) {
                _nandBusy = FALSE;
                _wbcState = WUD_STATE_WBC_START;
                nextState = WUD_STATE_INIT_IMPORT_WBC;
            }
        }
    }

    return nextState;
}

static BOOL WUDiIsRegistered(BD_ADDR addr) {
    int i;

    for (i = 0; i < _scArray.num; i++) {
        if (WUD_BDCMP(_scArray.regist[i].addr, addr) == 0) {
            return TRUE;
        }
    }

    return FALSE;
}

static WUDInitState WUDiGetRegisteredDevice(void) {
    WUDDevInfo* pInfo;
    int i;
    int j;
    int count;
    int smpCount;
    u8 num;
    BD_ADDR empty;

    memset(&_scArray, 0, sizeof(SCBtDeviceInfoArray));
    memset(&_scCmpArray, 0, sizeof(SCBtCmpDevInfoArray));
    memset(empty, 0, sizeof(empty));

    SCGetBtDeviceInfoArray(&_scArray);
    SCGetBtCmpDevInfoArray(&_scCmpArray);

    _wcb.syncType = WUD_SYNC_TYPE_STANDARD;
    count = _scArray.num;

    for (i = 0, num = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (count == 0) {
            break;
        }

        if (!WUD_DEV_NAME_IS_CNT(_scArray.regist[i].info.devName)) {
            memset(&_scArray.regist[i], 0, sizeof(SCBtDeviceInfo));
        }

        if (WUD_BDCMP(_scArray.regist[i].addr, empty) == 0) {
            if (i < WUD_MAX_DEV_ENTRY_FOR_STD - 1) {
                // Close the gap with the next valid entry
                for (j = i + 1; j < WUD_MAX_DEV_ENTRY_FOR_STD; j++) {
                    if (WUD_DEV_NAME_IS_CNT(_scArray.regist[j].info.devName)) {
                        memcpy(&_scArray.regist[i], &_scArray.regist[j], sizeof(SCBtDeviceInfo));
                        memset(&_scArray.regist[j], 0, sizeof(SCBtDeviceInfo));
                        goto found;
                    }
                }
            }

            continue;
        }

    found:
        pInfo = WUDiGetNewDevInfo();

        if (pInfo != NULL) {
            WUD_BDCPY(pInfo->devAddr, _scArray.regist[i].addr);
            memcpy(&pInfo->conf, &_scArray.regist[i].info, sizeof(SCDevInfo));

            pInfo->status = 1;
            pInfo->sync_type = 0;
            pInfo->UNK_0x5C = 2;
            pInfo->subclass = 2;  // subclass 2 is marked as reserved
            pInfo->hhAttrMask = WUD_HH_ATTR_MASK;
            pInfo->appID = 3;

            num++;
            count--;
        }
    }

    if (_wbcEnabled && WUD_DEV_NAME_IS_WBC(_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info.devName)) {
        pInfo = WUDiGetNewDevInfo();

        if (pInfo == NULL) {
            pInfo = WUDiGetDevInfoIndex(WUD_MAX_DEV_ENTRY_FOR_STD - 1);
            num--;
        }

        WUD_BDCPY(pInfo->devAddr, _scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].addr);
        memcpy(&pInfo->conf, &_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info, 19);
        memcpy(pInfo->linkKey, _scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info.at_0x14, LINK_KEY_LEN);

        pInfo->status = 1;
        pInfo->sync_type = 0;
        pInfo->subclass = 2;
        pInfo->hhAttrMask = WUD_HH_ATTR_MASK;
        pInfo->appID = 3;
        pInfo->UNK_0x5C = 3;

        memset(&_scArray.regist[num], 0, sizeof(SCBtDeviceInfo));
        WUD_BDCPY(_scArray.regist[num].addr, _scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].addr);
        memcpy(&_scArray.regist[num].info, &_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info, 19);
        num++;
    }

    _scArray.num = num;

    _wcb.syncType = WUD_SYNC_TYPE_SIMPLE;
    smpCount = _scCmpArray.num;

    for (i = WUD_MAX_DEV_ENTRY_FOR_SMP - 1; i >= 0; i--) {
        if (smpCount == 0) {
            break;
        }

        if (WUD_BDCMP(_scCmpArray.info[i].bd_addr, empty) == 0) {
            continue;
        }

        if (WUDiIsRegistered(_scCmpArray.info[i].bd_addr)) {
            continue;
        }

        pInfo = WUDiGetNewDevInfo();

        if (pInfo != NULL) {
            WUD_BDCPY(pInfo->devAddr, _scCmpArray.info[i].bd_addr);
            memcpy(&pInfo->conf, _scCmpArray.info[i].bd_name, sizeof(SCDevInfo));
            memcpy(pInfo->linkKey, _scCmpArray.info[i].link_key, LINK_KEY_LEN);

            pInfo->status = 1;
            pInfo->sync_type = 1;
            pInfo->UNK_0x5C = 3;

            if (WUD_DEV_NAME_IS_CNT_01(pInfo->conf.devName)) {
                pInfo->subclass = 2;
                pInfo->hhAttrMask = WUD_HH_ATTR_MASK;
                pInfo->appID = 3;
            }

            WUDiMoveTopSmpDevInfoPtr(pInfo);
            smpCount--;
        }
    }

    _wcb.syncType = WUD_SYNC_TYPE_STANDARD;
    _wcb.initState = WUD_STATE_INIT_FLUSH;

    memset(&_scCmpArray, 0, sizeof(SCBtCmpDevInfoArray));
    SCSetBtDeviceInfoArray(&_scArray);
    SCSetBtCmpDevInfoArray(&_scCmpArray);
    SCFlushAsync(InitFlushCallback);

    return WUD_STATE_INIT_DONE;
}

static void WBCImportCallback(s32 result, NANDCommandBlock* pBlock) {
#pragma unused(pBlock)

    _nandBusy = FALSE;

    switch (_wbcState) {
    case WUD_STATE_WBC_OPEN: {
        _wbcState = result == NAND_RESULT_OK ? _wbcState + 1 : WUD_STATE_WBC_ERROR;
        break;
    }

    case WUD_STATE_WBC_SEEK: {
        _wbcState = result == 0 ? _wbcState + 1 : WUD_STATE_WBC_CLOSE;
        break;
    }

    case WUD_STATE_WBC_READ: {
        _wbcState = result == WUD_WBC_FILE_SIZE ? _wbcState + 1 : WUD_STATE_WBC_CLOSE;
        break;
    }

    default: {
        _wbcState = WUD_STATE_WBC_DONE;
        break;
    }
    }
}

static void WBCImportFlushCallback(u32 status) {
#pragma unused(status)

    _nandBusy = FALSE;
    _wbcState++;
}

static WUDInitState WUDiImportWBC(void) {
    LINK_KEY empty = {0};
    const char* gameName = "RFNJ";
    WUDInitState nextState = WUD_STATE_INIT_IMPORT_WBC;
    const char* path = WUD_WBC_FILE_PATH;
    u32 checkSum;

    if (_nandBusy) {
        return WUD_STATE_INIT_IMPORT_WBC;
    }

    if (_wbcWork == NULL || ((u32)_wbcWork & 31) != 0) {
        OSPanic(__FILE__, 2745, "Error: the workarea for synchronizing WBC pairing information is not allocated.\n");
    }

    switch (_wbcState) {
    case WUD_STATE_WBC_START: {
        _wbcState = NANDInit() == NAND_RESULT_OK ? WUD_STATE_WBC_OPEN : WUD_STATE_WBC_ERROR;
        break;
    }

    case WUD_STATE_WBC_OPEN: {
        if (SCGetProductGameRegion() == 0) {
            _nandBusy = TRUE;
            _wbcCheckSum = 0;
            NANDOpenAsync(path, &_wbcFile, NAND_ACCESS_READ, WBCImportCallback, &_wbcBlock);
        } else {
            _wbcState = WUD_STATE_WBC_DONE;
        }
        break;
    }

    case WUD_STATE_WBC_SEEK: {
        _nandBusy = TRUE;
        NANDSeekAsync(&_wbcFile, 0, 0, WBCImportCallback, &_wbcBlock);
        break;
    }

    case WUD_STATE_WBC_READ: {
        _nandBusy = TRUE;
        NANDReadAsync(&_wbcFile, _wbcWork, WUD_WBC_FILE_SIZE, WBCImportCallback, &_wbcBlock);
        break;
    }

    case WUD_STATE_WBC_CHECK: {
        memcpy(&_wbcInfo, (u8*)_wbcWork + WUD_WBC_INFO_OFFSET, offsetof(WUDWBCInfo, checkSum));
        memcpy(&checkSum, (u8*)_wbcWork + WUD_WBC_INFO_OFFSET + offsetof(WUDWBCInfo, checkSum), sizeof(checkSum));

        _wbcCheckSum = WUDiCalcCheckSum(0, _wbcWork, WUD_WBC_INFO_OFFSET);

        if (checkSum !=
            WUDiCalcCheckSum(_wbcCheckSum, (u8*)_wbcWork + WUD_WBC_INFO_OFFSET, offsetof(WUDWBCInfo, checkSum))) {
            _wbcState = WUD_STATE_WBC_CLOSE;
            break;
        }

        if (WUD_BDCMP(_wbcInfo.devAddr, empty) == 0) {
            _wbcState = WUD_STATE_WBC_CLOSE;
            break;
        }

        if (memcmp(OSGetAppGamename(), gameName, 4) != 0 && memcmp(_wbcInfo.linkKey, empty, LINK_KEY_LEN) == 0) {
            _wbcState = WUD_STATE_WBC_CLOSE;
            break;
        }

        memset(_wbcWork, 0, WUD_WBC_FILE_SIZE);
        memset(&_scArray, 0, sizeof(SCBtDeviceInfoArray));
        SCGetBtDeviceInfoArray(&_scArray);

        WUD_BDCPY(_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].addr, _wbcInfo.devAddr);
        memcpy(&_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info, _wbcInfo.devName, sizeof(SCDevInfo));
        memcpy(_scArray.active[WUD_WBC_ENTRY - WUD_MAX_DEV_ENTRY_FOR_STD].info.at_0x14, _wbcInfo.linkKey, LINK_KEY_LEN);
        SCSetBtDeviceInfoArray(&_scArray);

        _nandBusy = TRUE;
        SCFlushAsync(WBCImportFlushCallback);
        break;
    }

    case WUD_STATE_WBC_CLOSE: {
        _nandBusy = TRUE;
        NANDCloseAsync(&_wbcFile, WBCImportCallback, &_wbcBlock);
        break;
    }

    default: {
        nextState = WUD_STATE_INIT_GET_DEV_INFO;
        break;
    }
    }

    return nextState;
}

static WUDInitState WUDiInitComplete(void) {
    WUDControlBlock* p = &_wcb;

    OSCancelAlarm(&p->alarm);
    p->libStatus = WUD_LIB_STATUS_1;

    BTA_EnableBluetooth(WUDSecurityCallback);
    return WUD_STATE_INIT_INITIALIZED;
}

static void InitHandler(void) {
    WUDControlBlock* p = &_wcb;

    switch (p->initState) {
    case WUD_STATE_INIT_WAIT_FOR_INITIALIZATION: {
        p->initState = WUDiWaitDeviceUp();
        break;
    }

    case WUD_STATE_INIT_WAIT_FOR_SC: {
        p->initState = WUDiWaitSCSetup();
        break;
    }

    case WUD_STATE_INIT_GET_DEV_INFO: {
        WUDiGetRegisteredDevice();
        break;
    }

    case WUD_STATE_INIT_DONE: {
        p->initState = WUDiInitComplete();
        break;
    }

    case WUD_STATE_INIT_IMPORT_WBC: {
        p->initState = WUDiImportWBC();
        break;
    }
    }
}

static void InitHandler0(OSAlarm* pAlarm, OSContext* pContext) {
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)InitHandler, (u32)__WUDHandlerStack + sizeof(__WUDHandlerStack));
}

static void ShutFlushCallback(u32 status) {
#pragma unused(status)

    _wcb.shutdownState = WUD_STATE_SHUTDOWN_DONE;
}

static void WUDiContMapTableFlush(void) {
    WUDControlBlock* p = &_wcb;
    BOOL success = _stackReady;

    if (SCCheckStatus() == SC_STATUS_BUSY) {
        return;
    }

    success &= SCSetBtDeviceInfoArray(&_scArray);
    success &= SCSetBtCmpDevInfoArray(&_scCmpArray);

    if (success) {
        p->shutdownState = WUD_STATE_SHUTDOWN_FLUSH_SETTINGS;
        SCFlushAsync(ShutFlushCallback);
    } else {
        p->shutdownState = WUD_STATE_SHUTDOWN_DONE;
    }
}

static void WUDiShutdownComplete(void) {
    WUDControlBlock* p = &_wcb;

    OSCancelAlarm(&p->alarm);
    BTA_DisableBluetooth();
}

static void ShutdownHandler(void) {
    WUDControlBlock* p = &_wcb;

    switch (p->shutdownState) {
    case WUD_STATE_SHUTDOWN_STORE_SETTINGS: {
        WUDiContMapTableFlush();
        break;
    }

    case WUD_STATE_SHUTDOWN_DONE: {
        WUDiShutdownComplete();
        break;
    }
    }
}

static void ShutdownHandler0(OSAlarm* pAlarm, OSContext* pContext) {
    OSSwitchFiberEx((u32)pAlarm, (u32)pContext, 0, 0, (u32)ShutdownHandler, (u32)__WUDHandlerStack + sizeof(__WUDHandlerStack));
}

static void WUDiInitDevice(void) {
    WUDControlBlock* p = &_wcb;
    int i;

    for (i = 0; i < WUD_MAX_DEV_ENTRY; i++) {
        WUDiSetDevAddrForHandle(i, NULL);
        WUDiSetQueueSizeForHandle(i, 0);
        WUDiSetNotAckNumForHandle(i, 0);
    }

    p->smpListTail = &p->smpList[WUD_MAX_DEV_ENTRY_FOR_SMP - 1];
    p->smpListHead = &p->smpList[0];

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        p->smpList[i].devInfo = &p->smpDevs[WUD_MAX_DEV_ENTRY_FOR_SMP - 1 - i];
        p->smpList[i].prev = i == 0 ? NULL : &p->smpList[i - 1];
        p->smpList[i].next = i == WUD_MAX_DEV_ENTRY_FOR_SMP - 1 ? NULL : &p->smpList[i + 1];
    }

    p->stdListTail = &p->stdList[WUD_MAX_DEV_ENTRY_FOR_STD - 1];
    p->stdListHead = &p->stdList[0];

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        p->stdList[i].devInfo = &p->stdDevs[i];
        p->stdList[i].prev = i == 0 ? NULL : &p->stdList[i - 1];
        p->stdList[i].next = i == WUD_MAX_DEV_ENTRY_FOR_STD - 1 ? NULL : &p->stdList[i + 1];
    }

    p->syncState = WUD_STATE_SYNC_START;
    p->linkKeyState = WUD_STATE_LINK_KEY_START;
    p->deleteState = WUD_STATE_DELETE_START;
    p->stackState = WUD_STATE_STACK_START;
    p->initState = WUD_STATE_INIT_START;
    p->shutdownState = WUD_STATE_SHUTDOWN_START;

    p->syncSkipChecks = FALSE;
    p->syncType = WUD_SYNC_TYPE_STANDARD;
    p->syncLoopNum = 1;

    p->connectable = FALSE;
    p->discoverable = FALSE;

    p->libStatus = WUD_LIB_STATUS_0;
    p->pmID = 0;
    p->syncRssi = -65;

    memset(p->hostAddr, 0, BD_ADDR_LEN);
    memset(p->pairAddr, 0, BD_ADDR_LEN);

    p->bufferStatus0 = 0;
    p->bufferStatus1 = 10;

    WUDiClearDevice();
}

BOOL WUDInit(void) {
    WUDControlBlock* p = &_wcb;

    if (_initialized) {
        return FALSE;
    }

    BTA_Init();
    bta_sys_set_trace_level(__bte_trace_level);
    L2CA_SetTraceLevel(__bte_trace_level);
    SDP_SetTraceLevel(__bte_trace_level);

    p->syncStdCB = NULL;
    p->syncSmpCB = NULL;
    p->clearDevCB = NULL;
    p->hidConnCB = NULL;
    p->hidRecvCB = NULL;

    p->initState = WUD_STATE_INIT_WAIT_FOR_INITIALIZATION;
    p->initWait = 20;

    SCInit();

    if (_wbcEnabled && _wbcInitCallback != NULL) {
        _wbcInitCallback();
    }

    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), InitHandler0);

    _initialized = TRUE;
    _scFlush = FALSE;
    return TRUE;
}

void WUDRegisterAllocator(WUDAllocFunc pAllocFunc, WUDFreeFunc pFreeFunc) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    p->allocFunc = pAllocFunc;
    p->freeFunc = pFreeFunc;

    OSRestoreInterrupts(enabled);
}

void WUDShutdown(BOOL saveSimple) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    WUDDevInfoList* pIt;
    int i;

    enabled = OSDisableInterrupts();

    if (WUDIsBusy()) {
        OSCancelAlarm(&p->alarm);
    }

    memset(_scArray.regist, 0, sizeof(_scArray.regist));

    i = 0;
    for (pIt = _wcb.stdListHead; pIt != NULL; pIt = pIt->next) {
        WUD_BDCPY(_scArray.regist[i].addr, pIt->devInfo->devAddr);
        memcpy(&_scArray.regist[i].info, &pIt->devInfo->conf, sizeof(SCDevInfo));
        i++;
    }

    _scArray.num = WUDiGetDevNumber();

    memset(_scCmpArray.info, 0, sizeof(_scCmpArray.info));

    if (saveSimple) {
        i = 0;
        for (pIt = _wcb.smpListHead; pIt != NULL; pIt = pIt->next) {
            WUD_BDCPY(_scCmpArray.info[i].bd_addr, pIt->devInfo->devAddr);
            memcpy(_scCmpArray.info[i].bd_name, &pIt->devInfo->conf, sizeof(SCDevInfo));
            memcpy(_scCmpArray.info[i].link_key, pIt->devInfo->linkKey, LINK_KEY_LEN);
            i++;
        }

        _scCmpArray.num = WUDiGetDevSmpNumber();
    } else {
        _scCmpArray.num = 0;
    }

    p->shutdownState = WUD_STATE_SHUTDOWN_STORE_SETTINGS;

    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), ShutdownHandler0);

    p->libStatus = WUD_LIB_STATUS_4;

    OSRestoreInterrupts(enabled);
}

extern u32 __ntd_get_allocated_mem_size(void);

u32 WUDGetAllocatedMemSize(void) {
    return __ntd_get_allocated_mem_size();
}

WUDLibStatus WUDGetStatus(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    s8 libStatus = p->libStatus;

    OSRestoreInterrupts(enabled);
    return libStatus;
}

u8 WUDGetBufferStatus(void) {
    WUDControlBlock* p = &_wcb;
    u8 status;
    BOOL enabled = OSDisableInterrupts();

    status = p->bufferStatus1 - p->bufferStatus0;

    OSRestoreInterrupts(enabled);
    return status;
}

void WUDSetSniffMode(BD_ADDR addr, s32 interval) {
    WUDControlBlock* p = &_wcb;
    tBTM_PM_PWR_MD block;

    if (interval > 0) {
        block.mode = BTM_PM_MD_SNIFF;
    } else {
        block.mode = BTM_PM_MD_ACTIVE;
    }

    block.max = interval;
    block.min = interval;
    block.attempt = 1;
    block.timeout = 0;

    BTM_SetPowerMode(p->pmID, addr, &block);
}

WUDSyncDeviceCallback WUDSetSyncSimpleCallback(WUDSyncDeviceCallback pCallback) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    WUDSyncDeviceCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->syncSmpCB;
    p->syncSmpCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

WUDClearDeviceCallback WUDSetClearDeviceCallback(WUDClearDeviceCallback pCallback) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    WUDClearDeviceCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->clearDevCB;
    p->clearDevCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

static BOOL StartSyncDevice(u8 syncType, s8 syncLoopNum, u8 option, BOOL syncSkipChecks) {
    WUDControlBlock* p = &_wcb;
    BOOL success = FALSE;
    BOOL enabled;
    u32 libStatus;

    enabled = OSDisableInterrupts();
    libStatus = p->libStatus;
    OSRestoreInterrupts(enabled);

    if (libStatus == WUD_LIB_STATUS_3 && !WUDIsBusy()) {
        enabled = OSDisableInterrupts();

        _syncOption = option;

        p->syncState = WUD_STATE_SYNC_PREPARE_SEARCH;
        p->syncLoopNum = syncLoopNum;
        p->syncType = syncType;
        p->syncSkipChecks = syncSkipChecks ? TRUE : FALSE;
        p->syncedNum = 0;
        p->searchWait = 50;
        p->incomingWait = 200;

        OSCreateAlarm(&p->alarm);
        OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(20), SyncHandler0);

        OSRestoreInterrupts(enabled);

        success = TRUE;
    }

    return success;
}

static BOOL StartSyncStandard(void) {
    return StartSyncDevice(WUD_SYNC_TYPE_STANDARD, 3, 0, FALSE);
}

BOOL WUDStartFastSyncSimple(void) {
    return StartSyncDevice(WUD_SYNC_TYPE_SIMPLE, -1, 0, TRUE);
}

static BOOL StopSync(void) {
    WUDControlBlock* p = &_wcb;
    BOOL success = FALSE;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if (p->libStatus == WUD_LIB_STATUS_3) {
        if (p->syncLoopNum != 0) {
            if (p->syncState == WUD_STATE_SYNC_WAIT_FOR_SEARCH_RESULT) {
                BTA_DmSearchCancel();
            }

            p->syncLoopNum = 0;
        }

        success = TRUE;
    }

    OSRestoreInterrupts(enabled);
    return success;
}

// Also keeps the console from accepting connections once the sync has ended.
BOOL WUDCancelSyncDevice(void) {
    _hideAfterSync = TRUE;
    return StopSync();
}

BOOL WUDStopSyncSimple(void) {
    return StopSync();
}

BOOL WUDStartClearDevice(void) {
    WUDControlBlock* p = &_wcb;
    BOOL success;
    BOOL enabled;
    u32 libStatus;

    success = FALSE;

    enabled = OSDisableInterrupts();
    libStatus = p->libStatus;

    OSRestoreInterrupts(enabled);

    if (libStatus == WUD_LIB_STATUS_3 && !WUDIsBusy()) {
        enabled = OSDisableInterrupts();

        p->deleteState = WUD_STATE_DELETE_DISALLOW_INCOMING;

        OSCreateAlarm(&p->alarm);
        OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(20), DeleteAllHandler0);

        OSRestoreInterrupts(enabled);

        success = TRUE;
    }

    return success;
}

BOOL WUDSetDisableChannel(s8 afhChannel) {
    int first = 0;
    int last = 0;
    BOOL success = FALSE;
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    u32 libStatus;
    tBTM_STATUS status;

    if (afhChannel < 0 || afhChannel > 13) {
        return FALSE;
    }

    enabled = OSDisableInterrupts();
    libStatus = p->libStatus;
    OSRestoreInterrupts(enabled);

    if (libStatus == WUD_LIB_STATUS_3) {
        if (!afhChannel) {
            first = 0xFF;
            last = 0xFF;
        } else {
            first = (afhChannel + 1) * 5 - 14;
            last = (afhChannel + 1) * 5 + 14;

            if (first < 0) {
                first = 0;
            }

            if (last > 78) {
                last = 78;
            }
        }

        status = BTM_SetAfhChannels(first, last);

        success = TRUE;
    }

    return success;
}

WUDHidRecvCallback WUDSetHidRecvCallback(WUDHidRecvCallback pCallback) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    WUDHidRecvCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->hidRecvCB;
    p->hidRecvCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

WUDHidConnCallback WUDSetHidConnCallback(WUDHidConnCallback pCallback) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    WUDHidConnCallback pOldCallback;

    enabled = OSDisableInterrupts();

    pOldCallback = p->hidConnCB;
    p->hidConnCB = pCallback;

    OSRestoreInterrupts(enabled);
    return pOldCallback;
}

void WUDSetVisibility(u8 disc, u8 conn) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    p->discoverable = disc;
    p->connectable = conn;

    OSRestoreInterrupts(enabled);
    BTA_DmSetVisibility(disc, conn);
}

u8 WUDGetConnectable(void) {
    WUDControlBlock* p = &_wcb;
    u8 connectable;
    BOOL enabled = OSDisableInterrupts();

    connectable = p->connectable;

    OSRestoreInterrupts(enabled);
    return connectable;
}

void reset_again_cb(void* p1) {
#pragma unused(p1)

    WUDiInitSub();
}

void reset_again(void) {
    BTM_DeviceReset(reset_again_cb);
}

static void install_patch_cb(tBTM_VSC_CMPL* p1) {
    if ((patch_num == install_num && p1 != NULL) || p1 == NULL) {
        reset_again();
    } else {
        WUDiInstallPatch();
    }
}

static void write_patch_cb(tBTM_VSC_CMPL* p1) {
    if (p1 != NULL) {
        if (size == (u32)offset) {
            install_num = 0;
            patch_num = patch_install.num;
            WUDiInstallPatch();
        } else {
            WUDiWritePatch();
        }
    } else {
        reset_again();
    }
}

static void remove_patch_cb(tBTM_VSC_CMPL* p1) {
    if (p1 != NULL) {
        offset = 0;
        WUDiWritePatch();
    } else {
        reset_again();
    }
}

static void WUDiRemovePatch(void) {
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_INSTALL_PATCH, sizeof(remove_patch), remove_patch, remove_patch_cb);
}

static void WUDiWritePatch(void) {
    u8 buf[WUD_PATCH_BUFFER_SIZE];
    int i;
    u8 length;

    length = MIN(size - offset, WUD_PATCH_BUFFER_SIZE - sizeof(u32));

    for (i = 0; i < (s32)sizeof(u32); i++) {
        buf[i] = (addr + offset) >> i * 8;
    }

    for (i = 0; i < (s32)length; i++) {
        buf[(s32)sizeof(u32) + i] = patch_binary[sizeof(size) + sizeof(offset) + offset + i];
    }

    offset += length;
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_WRITE_PATCH, (s32)sizeof(u32) + length, buf, write_patch_cb);
}

static void WUDiInstallPatch(void) {
    u8 buf[WUD_PATCH_BUFFER_SIZE];
    u8 num;

    num = MIN(patch_num - install_num, WUD_MAX_PATCHES);
    buf[offsetof(WUDPatchList, num)] = num;

    memcpy(&buf[offsetof(WUDPatchList, cmds)], patch_install.cmds[install_num].data, num * sizeof(WUDPatchCmd));

    install_num += num;
    BTM_VendorSpecificCommand(BT_VSC_NINTENDO_INSTALL_PATCH, sizeof(num) + num * sizeof(WUDPatchCmd), buf, install_patch_cb);
}

static void ipl_command_cb(tBTM_VSC_CMPL* p1) {
#pragma unused(p1)

    WUDiRemovePatch();
}

static void WUDiAppendRuntimePatch(void) {
    int i;

    size = 0;
    addr = 0;

    for (i = 0; i < (int)sizeof(u32); i++) {
        addr <<= 8;
        addr += patch_binary[3 - i];

        size <<= 8;
        size += patch_binary[7 - i];
    }

    if (__OSInIPL) {
        BTM_VendorSpecificCommand(BT_VSC_NINTENDO_0A, sizeof(ipl_command), ipl_command, ipl_command_cb);
    } else {
        WUDiRemovePatch();
    }
}

void WUDiGetFirmwareVersion(void) {
    tBTM_VERSION_INFO version;
    BTM_ReadLocalVersion(&version);

    if ((version.hci_revision & 0xFFF) == 167) {
        WUDiAppendRuntimePatch();
    } else {
        WUDiInitSub();
    }
}

void WUDiInitSub(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    int i;

    char devName[] = "Wii";
    DEV_CLASS devClass = {
        0x00,  // No designated Major Service Classes
        0x04,  // Major Device Class 4 (Audio/Video)
        0x48   // Minor Device Class 18 (Audio/Video -> Gaming/Toy)
    };

    BTA_DmSetDeviceName(devName);
    BTM_SetDeviceClass(devClass);

    BTM_RegisterForVSEvents(&WUDVendorSpecificCallback);
    BTM_RegisterForDeviceStatusNotif(&WUDDeviceStatusCallback);
    BTM_PmRegister(BTM_PM_REG_SET | BTM_PM_REG_NOTIF, &p->pmID, &WUDPowerManagerCallback);

    BTM_WritePageTimeout(32768);
    BTM_SetDefaultLinkPolicy(HCI_ENABLE_MASTER_SLAVE_SWITCH | HCI_ENABLE_SNIFF_MODE);
    BTM_SetDefaultLinkSuperTout(3200);

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (p->stdDevs[i].status == 1) {
            WUDiRegisterDevice(p->stdDevs[i].devAddr);
        }
    }

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        if (p->smpDevs[i].status == 1) {
            WUDiRegisterDevice(p->smpDevs[i].devAddr);
        }
    }

    enabled = OSDisableInterrupts();
    p->libStatus = WUD_LIB_STATUS_3;
    _stackReady = TRUE;
    OSRestoreInterrupts(enabled);

    WUDSetVisibility(FALSE, TRUE);
}

void WUDiEnableStack(void) {
    WUDControlBlock* p = &_wcb;

    BTA_HhEnable(BTA_SEC_AUTHENTICATE, WUDHidHostCallback);

    p->stackState = WUD_STATE_STACK_GET_STORED_LINK_KEY;

    OSCreateAlarm(&p->alarm);
    OSSetPeriodicAlarm(&p->alarm, OSGetTime(), OSMillisecondsToTicks(10), EnableStackHandler0);
}

void WUDiAutoSync(void) {
    WUDControlBlock* p = &_wcb;
    WUDSyncDeviceCallback pSyncCallback;
    BOOL enabled;

    if (!WUDIsBusy()) {
        enabled = OSDisableInterrupts();
        pSyncCallback = p->syncStdCB;
        OSRestoreInterrupts(enabled);

        if (pSyncCallback != NULL) {
            pSyncCallback(WUD_RESULT_SYNC_WAITING, 0);
        } else {
            StartSyncStandard();
        }
    }
}

void WUDiDeleteAllLinkKeys(void) {
    WUDControlBlock* p = &_wcb;
    WUDClearDeviceCallback pClearCallback;
    s32 result;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    pClearCallback = p->clearDevCB;
    result = WUDIsBusy() ? -1 /* WUD_RESULT_DELETE_BUSY */
                           :
                           WUD_RESULT_DELETE_WAITING;

    OSRestoreInterrupts(enabled);

    if (pClearCallback != NULL) {
        pClearCallback(result);
    } else {
        WUDStartClearDevice();
    }
}

void WUDiRegisterDevice(BD_ADDR addr) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    pInfo = WUDiGetDevInfo(addr);

    BTA_DmAddDevice(pInfo->devAddr, pInfo->linkKey, 0, FALSE);

    if (WUD_DEV_NAME_IS_CNT(pInfo->conf.devName) || (WUD_DEV_NAME_IS_WBC(pInfo->conf.devName) && _wbcEnabled)) {
        tBTA_HH_DEV_DESCR desc;
        desc.dl_len = sizeof(descriptor);
        desc.dsc_list = descriptor;

        BTA_HhAddDev(pInfo->devAddr, pInfo->hhAttrMask, pInfo->subclass, pInfo->appID, desc);
    }

    if (pInfo->sync_type == 0 || pInfo->sync_type == 4 || pInfo->sync_type == 2 || pInfo->sync_type == 5) {
        p->devNums++;
    } else {
        p->devSmpNums++;
    }

    OSRestoreInterrupts(enabled);
}

void WUDiRemoveDevice(BD_ADDR addr) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    BOOL enabled = OSDisableInterrupts();

    pInfo = WUDiGetDevInfo(addr);

    if (pInfo != NULL) {
        if (WUD_DEV_NAME_IS_CNT(pInfo->conf.devName) || (WUD_DEV_NAME_IS_WBC(pInfo->conf.devName) && _wbcEnabled)) {
            BTA_HhRemoveDev(pInfo->devHandle);
        }

        BTA_DmRemoveDevice(pInfo->devAddr);

        if (pInfo->sync_type == 0 || pInfo->sync_type == 2 || pInfo->sync_type == 4 || pInfo->sync_type == 5) {
            p->devNums--;
        } else {
            p->devSmpNums--;
        }

        memset(pInfo, 0, sizeof *pInfo);
    }

    OSRestoreInterrupts(enabled);
}

WUDDevInfo* WUDiGetDevInfo(BD_ADDR addr) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    BOOL enabled;
    int i;

    pInfo = NULL;
    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (WUD_BDCMP(p->stdDevs[i].devAddr, addr) == 0) {
            pInfo = &p->stdDevs[i];
            break;
        }
    }

    if (pInfo == NULL) {
        for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
            if (WUD_BDCMP(p->smpDevs[i].devAddr, addr) == 0) {
                pInfo = &p->smpDevs[i];
                break;
            }
        }
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
}

WUDDevInfo* WUDiGetDevInfoIndex(int idx) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if (idx >= 0 && idx < WUD_MAX_DEV_ENTRY_FOR_STD) {
        pInfo = &p->stdDevs[idx];
    } else {
        pInfo = &p->smpDevs[idx - WUD_MAX_DEV_ENTRY_FOR_STD];
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
}

static WUDDevInfo* WUDiGetEmptyStdDevInfo(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo = NULL;
    int i;

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (p->stdDevs[i].status == 0) {
            pInfo = &p->stdDevs[i];
            break;
        }
    }

    return pInfo;
}

WUDDevInfo* WUDiGetNewDevInfo(void) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if (p->syncType == WUD_SYNC_TYPE_STANDARD) {
        pInfo = WUDiGetEmptyStdDevInfo();
    } else {
        pInfo = WUDiGetRemoveSmpDevice();
    }

    OSRestoreInterrupts(enabled);
    return pInfo;
}

void WUDiRemoveDevInfo(BD_ADDR addr) {
    WUDDevInfo* pInfo;
    BOOL enabled;

    pInfo = WUDiGetDevInfo(addr);
    if (pInfo == NULL) {
        return;
    }

    enabled = OSDisableInterrupts();
    memset(pInfo, 0, sizeof(WUDDevInfo));
    OSRestoreInterrupts(enabled);
}

void WUDiClearDevice(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    memset(p->stdDevs, 0, sizeof(WUDDevInfo) * WUD_MAX_DEV_ENTRY_FOR_STD);
    memset(p->smpDevs, 0, sizeof(WUDDevInfo) * WUD_MAX_DEV_ENTRY_FOR_SMP);

    p->devNums = 0;
    p->devSmpNums = 0;

    p->connectedNum = 0;
    p->linkedNum = 0;
    p->syncedNum = 0;

    OSRestoreInterrupts(enabled);
}

u8 WUDiGetDevNumber(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->devNums;

    OSRestoreInterrupts(enabled);
    return num;
}

u8 WUDiGetDevSmpNumber(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->devSmpNums;

    OSRestoreInterrupts(enabled);
    return num;
}

u8 WUDiGetConnNumber(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->connectedNum;

    OSRestoreInterrupts(enabled);
    return num;
}

u8 WUDiGetLinkNum(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->linkedNum;

    OSRestoreInterrupts(enabled);
    return num;
}

void WUDiMoveTopSmpDevInfoPtr(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        if (WUD_BDCMP(p->smpList[i].devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        if (WUD_BDCMP(p->smpListHead->devInfo->devAddr, p->smpList[i].devInfo->devAddr) == 0) {
            break;
        }

        p->smpList[i].prev->next = p->smpList[i].next;

        if (WUD_BDCMP(p->smpListTail->devInfo->devAddr, p->smpList[i].devInfo->devAddr) == 0) {
            p->smpListTail = p->smpList[i].prev;
        } else {
            p->smpList[i].next->prev = p->smpList[i].prev;
        }

        p->smpList[i].next = p->smpListHead;
        p->smpListHead->prev = &p->smpList[i];
        p->smpListHead = &p->smpList[i];

        p->smpList[i].prev = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

void WUDiMoveBottomSmpDevInfoPtr(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        if (WUD_BDCMP(p->smpList[i].devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        if (WUD_BDCMP(p->smpListTail->devInfo->devAddr, p->smpList[i].devInfo->devAddr) == 0) {
            break;
        }

        p->smpList[i].next->prev = p->smpList[i].prev;

        if (WUD_BDCMP(p->smpListHead->devInfo->devAddr, p->smpList[i].devInfo->devAddr) == 0) {
            p->smpListHead = p->smpList[i].next;
        } else {
            p->smpList[i].prev->next = p->smpList[i].next;
        }

        p->smpList[i].prev = p->smpListTail;
        p->smpListTail->next = &p->smpList[i];
        p->smpListTail = &p->smpList[i];

        p->smpList[i].next = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

WUDDevInfo* WUDiGetRemoveSmpDevice(void) {
    return _wcb.smpListTail->devInfo;
}

// The mixed index casts in the next functions decide which address calculations the compiler shares, and are needed to match.
void WUDiMoveTopOfDisconnectedSmpDevice(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    WUDSyncType i;
    BOOL enabled;
    WUDDevInfoList* pIt;
    WUDDevInfoList* pList;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
        pList = &p->smpList[i];
        if (WUD_BDCMP(pList->devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        for (pIt = p->smpListHead; pIt; pIt = pIt->next) {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0) {
                continue;
            }

            if (pIt->devInfo->status > 1) {
                continue;
            }

            if (WUD_BDCMP(p->smpListHead->devInfo->devAddr, p->smpList[(u32)i].devInfo->devAddr) == 0) {
                if (pIt == p->smpListHead->next) {
                    break;
                }

                p->smpListHead = p->smpList[i].next;
            } else {
                p->smpList[i].prev->next = p->smpList[i].next;
            }

            p->smpList[i].next->prev = p->smpList[(unsigned int)i].prev;

            if (pIt != p->smpListHead) {
                p->smpList[i].prev = pIt->prev;
                p->smpList[i].next = pIt;

                pIt->prev->next = pList;
                pIt->prev = &p->smpList[i];
            } else {
                p->smpList[i].prev = pIt;
                p->smpList[i].next = pIt->next;

                pIt->next->prev = pList;
                pIt->next = &p->smpList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(enabled);
}

void WUDiMoveTopStdDevInfoPtr(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        if (WUD_BDCMP(p->stdListHead->devInfo->devAddr, p->stdList[i].devInfo->devAddr) == 0) {
            break;
        }

        p->stdList[i].prev->next = p->stdList[i].next;

        if (WUD_BDCMP(p->stdListTail->devInfo->devAddr, p->stdList[i].devInfo->devAddr) == 0) {
            p->stdListTail = p->stdList[i].prev;
        } else {
            p->stdList[i].next->prev = p->stdList[i].prev;
        }

        p->stdList[i].next = p->stdListHead;
        p->stdListHead->prev = &p->stdList[i];
        p->stdListHead = &p->stdList[i];

        p->stdList[i].prev = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

void WUDiMoveBottomStdDevInfoPtr(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;
    int i;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        if (WUD_BDCMP(p->stdListTail->devInfo->devAddr, p->stdList[i].devInfo->devAddr) == 0) {
            break;
        }

        p->stdList[i].next->prev = p->stdList[i].prev;

        if (WUD_BDCMP(p->stdListHead->devInfo->devAddr, p->stdList[i].devInfo->devAddr) == 0) {
            p->stdListHead = p->stdList[i].next;
        } else {
            p->stdList[i].prev->next = p->stdList[i].next;
        }

        p->stdList[i].prev = p->stdListTail;
        p->stdListTail->next = &p->stdList[i];
        p->stdListTail = &p->stdList[i];

        p->stdList[i].next = NULL;

        break;
    }

    OSRestoreInterrupts(enabled);
}

WUDDevInfo* WUDiGetRemoveStdDevice(void) {
    return _wcb.stdListTail->devInfo;
}

void WUDiMoveTopOfDisconnectedStdDevice(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    WUDSyncType i;
    BOOL enabled;
    WUDDevInfoList* pIt;
    WUDDevInfoList* pList;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        pList = &p->stdList[i];
        if (WUD_BDCMP(pList->devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        for (pIt = p->stdListHead; pIt; pIt = pIt->next) {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0) {
                continue;
            }

            if (pIt->devInfo->status > 1) {
                if (WUD_DEV_NAME_IS_CNT(pIt->devInfo->conf.devName)) {
                    continue;
                }

                if (!_wbcEnabled) {
                    continue;
                }
            }

            if (WUD_BDCMP(p->stdListHead->devInfo->devAddr, p->stdList[(u32)i].devInfo->devAddr) == 0) {
                if (pIt == p->stdListHead->next)
                    break;

                p->stdListHead = p->stdList[i].next;
            } else {
                p->stdList[i].prev->next = p->stdList[i].next;
            }

            p->stdList[i].next->prev = p->stdList[(unsigned int)i].prev;

            if (pIt != p->stdListHead) {
                p->stdList[i].prev = pIt->prev;
                p->stdList[i].next = pIt;

                pIt->prev->next = pList;
                pIt->prev = &p->stdList[i];
            } else {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = pIt->next;

                pIt->next->prev = pList;
                pIt->next = &p->stdList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(enabled);
}

// Moves a device above the first empty entry, or to the very bottom when every entry is in use.
void WUDiMoveTopOfUnusedStdDevice(WUDDevInfo* pInfo) {
    WUDControlBlock* p = &_wcb;
    int i;
    BOOL enabled;
    WUDDevInfoList* pIt;

    enabled = OSDisableInterrupts();

    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_STD; i++) {
        if (WUD_BDCMP(p->stdList[i].devInfo->devAddr, pInfo->devAddr) != 0) {
            continue;
        }

        for (pIt = p->stdListHead; pIt; pIt = pIt->next) {
            if (WUD_BDCMP(pIt->devInfo->devAddr, pInfo->devAddr) == 0) {
                continue;
            }

            if (pIt->devInfo->status != 0 && pIt != p->stdListTail) {
                continue;
            }

            if (WUD_BDCMP(p->stdListHead->devInfo->devAddr, p->stdList[i].devInfo->devAddr) == 0) {
                if (pIt == p->stdListHead->next) {
                    break;
                }

                p->stdListHead = p->stdList[i].next;
            } else {
                p->stdList[i].prev->next = p->stdList[i].next;
            }

            p->stdList[i].next->prev = p->stdList[i].prev;

            if (pIt == p->stdListTail && pIt->devInfo->status != 0) {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = NULL;

                pIt->next = &p->stdList[i];
                p->stdListTail = &p->stdList[i];
            } else if (pIt != p->stdListHead) {
                p->stdList[i].prev = pIt->prev;
                p->stdList[i].next = pIt;

                pIt->prev->next = &p->stdList[i];
                pIt->prev = &p->stdList[i];
            } else {
                p->stdList[i].prev = pIt;
                p->stdList[i].next = pIt->next;

                pIt->next->prev = &p->stdList[i];
                pIt->next = &p->stdList[i];
            }

            break;
        }
    }

    OSRestoreInterrupts(enabled);
}

BOOL WUDIsBusy(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled;

    enabled = OSDisableInterrupts();

    if (p->syncState == WUD_STATE_SYNC_START &&
        p->deleteState == WUD_STATE_DELETE_START &&
        p->stackState == WUD_STATE_STACK_INITIALIZED &&
        p->initState == WUD_STATE_INIT_INITIALIZED) {
        OSRestoreInterrupts(enabled);
        return FALSE;
    }

    OSRestoreInterrupts(enabled);
    return TRUE;
}

static void CleanupCallback(tBTA_STATUS status) {
    WUDControlBlock* p = &_wcb;

    if (status == BTA_SUCCESS) {
        _initialized = FALSE;
        p->libStatus = WUD_LIB_STATUS_0;
        return;
    }
}

void WUDSecurityCallback(tBTA_DM_SEC_EVT event, tBTA_DM_SEC* pData) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    u8 i;

    tBTA_DM_ENABLE* pEnable;
    tBTA_DM_LINK_UP* pLinkUp;
    tBTA_DM_LINK_DOWN* pLinkDown;
    tBTA_DM_PIN_REQ* pPinReq;
    tBTA_DM_AUTH_CMPL* pAuthCmpl;

    switch (event) {
    case BTA_DM_ENABLE_EVT: {
        pEnable = &pData->enable;
        WUD_BDCPY(p->hostAddr, pEnable->bd_addr);

        WUDiEnableStack();
        p->libStatus = WUD_LIB_STATUS_2;
        break;
    }

    case BTA_DM_DISABLE_EVT: {
        BTA_CleanUp(CleanupCallback);
        break;
    }

    case BTA_DM_PIN_REQ_EVT: {
        pPinReq = &pData->pin_req;

        WUDiSetPinCode(pPinReq->bd_addr);
        break;
    }

    case BTA_DM_AUTH_CMPL_EVT: {
        pAuthCmpl = &pData->auth_cmpl;

        if (pAuthCmpl->key_type == HCI_LKEY_TYPE_COMBINATION) {
            break;
        }

        pInfo = WUDiGetDevInfo(pAuthCmpl->bd_addr);

        if (WUD_BDCMP(_work.devAddr, pAuthCmpl->bd_addr) == 0) {
            _work.status = 12;

            if (pInfo == NULL) {
                pInfo = &_work;
            }
        }

        memcpy(pInfo->linkKey, pAuthCmpl->key, LINK_KEY_LEN);
        break;
    }

    case BTA_DM_AUTHORIZE_EVT: {
        break;
    }

    case BTA_DM_LINK_UP_EVT: {
        pLinkUp = &pData->link_up;

        pInfo = WUDiGetDevInfo(pLinkUp->bd_addr);
        if (pInfo == NULL && WUD_BDCMP(pLinkUp->bd_addr, _work.devAddr) == 0) {
            pInfo = &_work;
        }

        if (pInfo == NULL || WUDiGetLinkNum() == WUD_MAX_CHANNELS) {
            btm_remove_acl(pLinkUp->bd_addr);

            break;
        }

        pInfo->status = pInfo->status == 2 ? 12 : 3;
        p->linkedNum++;
        break;
    }

    case BTA_DM_LINK_DOWN_EVT: {
        pLinkDown = &pData->link_down;

        pInfo = WUDiGetDevInfo(pLinkDown->bd_addr);
        if (pInfo != NULL) {
            pInfo->status = 1;
            p->linkedNum--;

            if (WUD_BDCMP(_work.devAddr, pLinkDown->bd_addr) == 0) {
                p->syncState = WUD_STATE_SYNC_ERROR;
            }

            if (pLinkDown->status == HCI_ERR_PEER_POWER_OFF) {
                for (i = 0; i < WUD_MAX_CHANNELS; i++) {
                    if (WUD_BDCMP(_scArray.info[WUD_MAX_DEV_ENTRY_FOR_STD + i].bd_addr, pLinkDown->bd_addr) == 0) {
                        memset(&_scArray.info[WUD_MAX_DEV_ENTRY_FOR_STD + i], 0, sizeof(SCBtDeviceInfoSingle));

                        _scFlush = TRUE;
                    }
                }
            }
        } else if (WUD_BDCMP(_work.devAddr, pLinkDown->bd_addr) == 0) {
            p->syncState = WUD_STATE_SYNC_ERROR;
            p->linkedNum--;
        } else {
        }

        if (p->linkedNum <= 255 && p->linkedNum >= 250) {
            OSReport("WARNING: link num count is reset.\n");
            p->linkedNum = 0;
        }
        break;
    }

    case BTA_DM_SIG_STRENGTH_EVT: {
        break;
    }

    case BTA_DM_BUSY_LEVEL_EVT: {
        break;
    }
    }
}

void WUDSearchCallback(tBTA_DM_SEARCH_EVT event, tBTA_DM_SEARCH* pData) {
    s32 timeout;

    switch (event) {
    case BTA_DM_INQ_RES_EVT: {
        tBTA_DM_INQ_RES* pResp = &pData->inq_res;

        _discRssi = pResp->rssi;

        if (_wcb.syncSkipChecks == TRUE || (_wcb.syncSkipChecks == FALSE && WUDiGetLinkNum() < WUD_MAX_CHANNELS - 1)) {
            timeout = 6400;
        } else {
            timeout = 32768;
        }

        BTM_WritePageTimeout(timeout);
        break;
    }

    case BTA_DM_INQ_CMPL_EVT: {
        break;
    }

    case BTA_DM_DISC_RES_EVT: {
        tBTA_DM_DISC_RES* dmDiscRes = &pData->disc_res;

        WUD_BDCPY(_discResp.devAddr, dmDiscRes->bd_addr);
        memcpy(_discResp.devName, dmDiscRes->bd_name, sizeof(_discResp.devName));

        _discResp.services = dmDiscRes->services;
        _discNumResps++;

        break;
    }

    case BTA_DM_DISC_CMPL_EVT: {
        _wcb.syncState = WUD_STATE_SYNC_CHECK_SEARCH_RESULT;
        break;
    }

    case BTA_DM_SEARCH_CANCEL_CMPL_EVT: {
        BTM_VendorSpecificCommand(BT_VSC_NINTENDO_WRITE_PATCH, sizeof(clear_command), clear_command, NULL);
        ClearDiscoverResult();

        _wcb.syncState = WUD_STATE_SYNC_CHECK_SEARCH_RESULT;
        break;
    }

    default: {
        break;
    }
    }
}

void WUDVendorSpecificCallback(UINT8 len, UINT8* pData) {
#pragma unused(len)

    u8 event = pData[0];
    WUDControlBlock* p = &_wcb;

    switch (event) {
    case WUD_VSE_INITIATE_PAIRING: {
        WUDiAutoSync();
        break;
    }

    case WUD_VSE_DELETE_ALL_KEYS: {
        WUDiDeleteAllLinkKeys();
        break;
    }

    case WUD_VSE_SI_PORT_STATUS: {
        p->serialPortStatus = pData[1];
        break;
    }

    case WUD_VSE_WATCH_DOG_RESET_HW: {
        // clang-format off
        OSPanic(__FILE__, 5387, "MODULE FATAL ERROR\n");
        // clang-format on
        break;
    }
    }
}

void WUDDeviceStatusCallback(tBTM_DEV_STATUS status) {
    if (status == BTM_DEV_STATUS_CMD_TOUT) {
        OSReport("---- WARNING: USB FATAL ERROR! ----\n");
    }
}

void WUDStoredLinkKeyCallback(void* p1) {
    tBTM_BD_ADDR_LINK_KEY_PAIR* pPair;
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    int i;

    tBTM_STORED_LINK_KEYS_EVT* pData = p1;
    tBTM_READ_STORED_LINK_KEY_COMPLETE* pRead;
    tBTM_WRITE_STORED_LINK_KEY_COMPLETE* pWrite;
    tBTM_DELETE_STORED_LINK_KEY_COMPLETE* pDelete;
    tBTM_RETURN_LINK_KEYS_EVT* pReturn;

    switch (pData->event) {
    case BTM_CB_EVT_RETURN_LINK_KEYS: {
        pReturn = p1;

        pPair = (tBTM_BD_ADDR_LINK_KEY_PAIR*)(pReturn + 1);
        i = 0;

        while (i < pReturn->num_keys) {
            pInfo = WUDiGetDevInfo(pPair->bd_addr);

            if (pInfo == NULL) {
                pInfo = WUDiGetNewDevInfo();

                if (pInfo == NULL) {
                    for (i = 0; i < WUD_MAX_DEV_ENTRY_FOR_SMP; i++) {
                        if (p->smpDevs[i].status == 0) {
                            pInfo = &p->smpDevs[i];
                            break;
                        }
                    }
                }

                if (pInfo) {
                    pInfo->UNK_0x5C = 1;
                    pInfo->status = 1;

                    WUD_BDCPY(pInfo->devAddr, pPair->bd_addr);
                    memcpy(pInfo->linkKey, pPair->link_key, LINK_KEY_LEN);
                }
            } else {
                WUD_BDCPY(pInfo->devAddr, pPair->bd_addr);
                memcpy(pInfo->linkKey, pPair->link_key, LINK_KEY_LEN);

                if (pInfo->UNK_0x5C == 2) {
                    pInfo->UNK_0x5C = 3;
                }

                WUD_BDCPY(p->pairAddr, pPair->bd_addr);
            }

            pPair++;
            i++;
        }

        break;
    }

    case BTM_CB_EVT_READ_STORED_LINK_KEYS: {
        pRead = p1;

        p->linkKeyState = WUD_STATE_LINK_KEY_START;
        break;
    }

    case BTM_CB_EVT_WRITE_STORED_LINK_KEYS: {
        pWrite = p1;

        p->linkKeyState = WUD_STATE_LINK_KEY_START;
        break;
    }

    case BTM_CB_EVT_DELETE_STORED_LINK_KEYS: {
        pDelete = p1;

        if (pDelete->num_keys == 0) {
        }

        p->linkKeyState = WUD_STATE_LINK_KEY_START;
        break;
    }

    default: {
        // clang-format off
        OSPanic(__FILE__, 5544, "Unknown event\n");
        // clang-format on
    }
    }
}

void WUDPowerManagerCallback(BD_ADDR addr, tBTM_PM_STATUS status, UINT16 value, UINT8 hciStatus) {
#pragma unused(value)

    WUDDevInfo* pInfo;

    pInfo = WUDiGetDevInfo(addr);
    if (pInfo == NULL) {
        if (WUD_BDCMP(_work.devAddr, addr) == 0) {
            pInfo = &_work;
        } else {
            return;
        }
    }

    switch (status) {
    case BTM_PM_STS_ACTIVE: {
        pInfo->status = 8;
        break;
    }

    case BTM_PM_STS_SNIFF: {
        pInfo->status = 9;
        break;
    }
    }
}

BD_ADDR_PTR _WUDGetDevAddr(UINT8 handle) {
    BD_ADDR_PTR pAddr;
    BOOL enabled = OSDisableInterrupts();

    if (handle < WUD_MAX_DEV_ENTRY) {
        pAddr = _dev_handle_to_bda[handle];
    } else {
        pAddr = NULL;
    }

    OSRestoreInterrupts(enabled);
    return pAddr;
}

u16 _WUDGetQueuedSize(s8 dev_handle) {
    u16 queuedSize;
    BOOL intrStatus = OSDisableInterrupts();

    if (dev_handle >= 0 && dev_handle < WUD_MAX_DEV_ENTRY) {
        queuedSize = WUDiGetQueueSizeForHandle(dev_handle);
    } else {
        queuedSize = 0;
    }

    OSRestoreInterrupts(intrStatus);
    return queuedSize;
}

u16 _WUDGetNotAckedSize(s8 dev_handle) {
    u16 notAckedSize;
    BOOL intrStatus = OSDisableInterrupts();

    if (dev_handle >= 0 && dev_handle < WUD_MAX_DEV_ENTRY) {
        notAckedSize = WUDiGetNotAckNumForHandle(dev_handle);
    } else {
        notAckedSize = 0;
    }

    OSRestoreInterrupts(intrStatus);
    return notAckedSize;
}

u8 _WUDGetLinkNumber(void) {
    WUDControlBlock* p = &_wcb;
    BOOL enabled = OSDisableInterrupts();

    u8 num = p->linkedNum;

    OSRestoreInterrupts(enabled);
    return num;
}

WUDDevInfo* WUDiGetDiscoverDevice(void) {
    return &_work;
}

void WUDSetDeviceHistory(int index, BD_ADDR_PTR pAddr) {
    if (pAddr == NULL) {
        memset(&_scArray.info[WUD_MAX_DEV_ENTRY_FOR_STD + index], 0, sizeof(SCBtDeviceInfoSingle));
    } else {
        WUD_BDCPY(_scArray.info[WUD_MAX_DEV_ENTRY_FOR_STD + index].bd_addr, pAddr);
    }

    _scFlush = TRUE;
}

BOOL WUDIsLatestDevice(int index, BD_ADDR_PTR pAddr) {
    if (pAddr == NULL) {
        return FALSE;
    }

    return WUD_BDCMP(_scArray.info[WUD_MAX_DEV_ENTRY_FOR_STD + index].bd_addr, pAddr) == 0;
}

void WUDUpdateSCSetting(void) {
    if (_scFlush && SCSetBtDeviceInfoArray(&_scArray)) {
        SCFlushAsync(NULL);
        _scFlush = FALSE;
    }
}

void WUDiSetDevAddrForHandle(u8 handle, BD_ADDR_PTR pAddr) {
    _dev_handle_to_bda[handle] = pAddr;
}

BD_ADDR_PTR WUDiGetDevAddrForHandle(u8 handle) {
    return _dev_handle_to_bda[handle];
}

void WUDiSetQueueSizeForHandle(u8 handle, u16 size) {
    _dev_handle_queue_size[handle] = size;
}

u16 WUDiGetQueueSizeForHandle(u8 handle) {
    return _dev_handle_queue_size[handle];
}

void WUDiSetNotAckNumForHandle(u8 handle, u16 num) {
    _dev_handle_notack_num[handle] = num;
}

u16 WUDiGetNotAckNumForHandle(u8 handle) {
    return _dev_handle_notack_num[handle];
}

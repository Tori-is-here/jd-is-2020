/**
 * WUDHidHost.c
 *
 * Handles the events that the Bluetooth stack reports about the connected Wii Remotes.
 *
 * Based on the WUDHidHost.c of the zeldaret/tp decompilation (CC0-1.0), extended to this version of the library.
 */
#include <revolution/wud.h>
#include <revolution/wpad/bte.h>
#include <revolution/os/OSInterrupt.h>
#include <cstring>

#include "__wud.h"

// reported after the queues of the controllers changed
#define WUD_HH_CUSTOM_EVT 15

typedef struct WUD_HH_EVT15 {
    /* 0x00 */ u16 status0;
    /* 0x02 */ u16 status1;
    /* 0x04 */ u16 linkedNum;

    /* 0x06 */ struct {
        /* 0x00 */ UINT8 handle;
        /* 0x02 */ UINT16 queueSize;
        /* 0x04 */ UINT16 notAckNum;
    } devices[];
} WUD_HH_EVT15;

void WUDHidHostCallback(tBTA_HH_EVT event, tBTA_HH* pData) {
    WUDControlBlock* p = &_wcb;
    WUDDevInfo* pInfo;
    tBTA_HH_CONN* pConn;
    tBTA_HH_CBDATA* pCbData;
    WUD_HH_EVT15* pEvt15;
    int i;

    switch (event) {
    case BTA_HH_ENABLE_EVT:
        p->hhFlags |= 1;
        break;

    case BTA_HH_DISABLE_EVT:
        break;

    case BTA_HH_OPEN_EVT:
        pConn = &pData->conn;

        if (pConn->status == BTA_HH_OK) {
            pInfo = WUDiGetDiscoverDevice();

            if (WUD_BDCMP(pInfo->devAddr, pConn->bda) != 0) {
                pInfo = WUDiGetDevInfo(pConn->bda);
            }

            switch (pInfo->status) {
            case 12:
                p->syncState = WUD_STATE_SYNC_REGISTER_DEVICE;
                break;
            case 2:
                p->syncState = WUD_STATE_SYNC_COMPLETE;
                break;
            }

            pInfo->status = 8;
            pInfo->devHandle = pConn->handle;
            p->connectedNum++;

            pInfo = WUDiGetDevInfo(pConn->bda);
            if (pInfo == NULL) {
                pInfo = WUDiGetDiscoverDevice();
            }

            WUDiSetDevAddrForHandle(pConn->handle, pInfo->devAddr);
            WUDiSetQueueSizeForHandle(pConn->handle, 0);
            WUDiSetNotAckNumForHandle(pConn->handle, 0);

            if (pInfo->sync_type == 3 || pInfo->sync_type == 1) {
                WUDiMoveTopSmpDevInfoPtr(pInfo);
            } else if (!WUDiIsWBCEnabled() ||
                       (WUDiIsWBCEnabled() && WUD_DEV_NAME_IS_CNT(pInfo->conf.devName))) {
                WUDiMoveTopStdDevInfoPtr(pInfo);
            }

            WUDSetSniffMode(pInfo->devAddr, 8);

            if (p->hidConnCB != NULL) {
                p->hidConnCB(pInfo, TRUE);
            }
        } else if (p->syncState != WUD_STATE_SYNC_START) {
            pInfo = WUDiGetDiscoverDevice();

            if (WUD_BDCMP(pConn->bda, pInfo->devAddr) == 0 && pInfo->status == 2) {
                if (WUDiGetDevInfo(pConn->bda) != NULL && pConn->status == 12) {
                    WUDiRemoveDevice(pConn->bda);
                    p->linkedNum--;
                }

                p->syncState = WUD_STATE_SYNC_ERROR;
            }
        } else if (WUDiGetDevInfo(pConn->bda) != NULL && pConn->status == 12) {
            pInfo = WUDiGetDevInfo(pConn->bda);

            if (pInfo != NULL) {
                if (pInfo->sync_type == 3 || pInfo->sync_type == 1) {
                    WUDiMoveBottomSmpDevInfoPtr(pInfo);
                } else {
                    WUDiMoveBottomStdDevInfoPtr(pInfo);
                }
            }

            WUDiRemoveDevice(pConn->bda);
            p->linkedNum--;
        }
        break;

    case BTA_HH_CLOSE_EVT:
        pCbData = &pData->dev_status;

        p->connectedNum--;

        pInfo = WUDiGetDevInfo(WUDiGetDevAddrForHandle(pCbData->handle));
        if (pInfo != NULL) {
            if (pInfo->sync_type == 3 || pInfo->sync_type == 1) {
                WUDiMoveTopOfDisconnectedSmpDevice(pInfo);
            } else if (!WUDiIsWBCEnabled() ||
                       (WUDiIsWBCEnabled() && WUD_DEV_NAME_IS_CNT(pInfo->conf.devName))) {
                WUDiMoveTopOfDisconnectedStdDevice(pInfo);
            }
        }

        WUDiSetDevAddrForHandle(pCbData->handle, NULL);
        WUDiSetQueueSizeForHandle(pCbData->handle, 0);
        WUDiSetNotAckNumForHandle(pCbData->handle, 0);

        if (p->hidConnCB != NULL) {
            p->hidConnCB(pInfo, FALSE);
        }
        break;

    case BTA_HH_ADD_DEV_EVT:
        pConn = &pData->dev_info;

        pInfo = WUDiGetDevInfo(pConn->bda);
        pInfo->devHandle = pConn->handle;

        WUDiSetDevAddrForHandle(pConn->handle, pInfo->devAddr);
        WUDiSetQueueSizeForHandle(pConn->handle, 0);
        WUDiSetNotAckNumForHandle(pConn->handle, 0);
        break;

    case WUD_HH_CUSTOM_EVT:
        pEvt15 = (WUD_HH_EVT15*)pData;

        p->bufferStatus0 = pEvt15->status0;
        p->bufferStatus1 = pEvt15->status1;

        if (p->linkedNum < pEvt15->linkedNum) {
            OSReport("WARNING: link num count is modified.\n");
            p->linkedNum = pEvt15->linkedNum;
        }

        for (i = 0; i < pEvt15->linkedNum; i++) {
            if (pEvt15->devices[i].handle < WUD_MAX_DEV_ENTRY) {
                WUDiSetQueueSizeForHandle(pEvt15->devices[i].handle, pEvt15->devices[i].queueSize);
                WUDiSetNotAckNumForHandle(pEvt15->devices[i].handle, pEvt15->devices[i].notAckNum);
            }
        }
        break;
    }
}

void bta_hh_co_data(UINT8 handle, UINT8* pReport, UINT16 len, tBTA_HH_PROTO_MODE mode, UINT8 subClass, UINT8 appId) {
#pragma unused(mode, subClass)
    WUDControlBlock* p = &_wcb;

    if (appId == 3) {
        if (p->hidRecvCB != NULL) {
            p->hidRecvCB(handle, pReport, len);
        }
    }
}

void bta_hh_co_open(UINT8 handle, UINT8 subClass, UINT16 attrMask, UINT8 appId) {
#pragma unused(handle, subClass, attrMask, appId)
}

void bta_hh_co_close(UINT8 handle, UINT8 appId) {
#pragma unused(handle, appId)
}

BOOL bta_dm_co_get_compress_memory(tBTA_SYS_ID id, UINT8** ppMemory, UINT32* memorySize) {
#pragma unused(id, ppMemory, memorySize)
    return FALSE;
}

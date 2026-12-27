#ifndef UUSB_H
#define UUSB_H

#include "bt_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Endpoints of the Bluetooth module */
#define UUSB_CH_CTRL        0       /* commands */
#define UUSB_CH_INTR        1       /* events */
#define UUSB_CH_BULK        2       /* ACL data */
#define UUSB_CH_ISOC        3       /* SCO data */

/* Events of the callback of UUSB_Open */
#define UUSB_CLOSE_EVT      4

typedef void (tUUSB_CBACK)(int event, INT8 status);

typedef struct {
    UINT32 unk0;
    UINT16 vid;
    UINT16 pid;
    UINT16 btu_task_id;
    UINT8 unkA;
    UINT8 unkB;
} tUUSB_CFG;

void UUSB_Register(tUUSB_CFG* p_cfg);
void UUSB_Open(tUUSB_CFG* p_cfg, tUUSB_CBACK* p_cback);
UINT16 UUSB_Read(UINT8 port, UINT8* p_data, UINT16 len);
UINT16 UUSB_Write(int port, UINT8* p_data, UINT16 len, BT_HDR* p_msg);
void UUSB_Close(void);
void UUSB_Unregister(void);

#ifdef __cplusplus
}
#endif

#endif

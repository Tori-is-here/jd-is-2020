/******************************************************************************
 *
 *  Copyright 2016 The Android Open Source Project
 *  Copyright 2002-2012 Broadcom Corporation
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at:
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 *
 *  Modified for this project: adapted to the older version of the stack used on the Wii.
 *
 ******************************************************************************/

/******************************************************************************
 *
 *  This file contains HID DEVICE internal definitions
 *
 ******************************************************************************/

#ifndef HIDD_INT_H
#define HIDD_INT_H

#include "gki.h"
#include "hidd_api.h"
#include "hid_conn.h"
#include "l2c_api.h"
#include "btm_api.h"

enum
{
    HID_DEV_ST_NO_CONN,
    HID_DEV_ST_CONNECTING,
    HID_DEV_ST_CONNECTED,
    HID_DEV_ST_DISC_ING
};

#define HIDD_PM_NO_MODE         0xFF    /* No power mode is waiting to be set */
#define HIDD_PM_ERR_BASE        0x37    /* BTM errors are reported after the errors of HCI */

typedef struct dev_ctb
{
    BD_ADDR                 host_addr;
    UINT8                   unk06[2];       /* Not used by any function of the game */
    UINT8                   dev_state;
    UINT8                   conn_tries;
    UINT8                   unk0A[6];       /* Not used by any function of the game */

    tHID_CONN               conn;           /* L2CAP channel info */

    TIMER_LIST_ENT          idle_tle;       /* Timer used for inactivity timing */
    tBTM_PM_PWR_MD          busy_md;        /* Power mode of a busy connection */
    tBTM_PM_PWR_MD          idle_md;        /* Power mode of an idle connection */
    tBTM_PM_PWR_MD          susp_md;        /* Power mode of a suspended connection */

    UINT8                   curr_mode;      /* Current power mode */
    UINT16                  curr_interval;  /* Interval of the current power mode */
    BOOLEAN                 pm_busy;        /* Waiting for a change of the power mode */

#define HIDD_PM_ST_BUSY         0
#define HIDD_PM_ST_IDLE         1
    UINT8                   pm_state;
    tBTM_PM_PWR_MD          final_md;       /* Power mode to reach */

    UINT8                   unk7A[0x4A];    /* Not used by any function of the game */

    tHID_DEV_HOST_CALLBACK  *callback;
    tL2CAP_CFG_INFO         l2cap_cfg;
    tL2CAP_CFG_INFO         l2cap_intr_cfg;
    BOOLEAN                 reg_flag;
    UINT8                   trace_level;
} tHID_DEV_CTB;

#ifdef __cplusplus
extern "C"
{
#endif

extern tHID_STATUS hidd_conn_initiate (void);

extern void hidd_proc_repage_timeout (TIMER_LIST_ENT *p_tle);

extern BOOLEAN hidd_pm_set_now (tBTM_PM_PWR_MD *p_req_md);
extern void hidd_pm_proc_mode_change (UINT8 hci_status, UINT8 mode, UINT16 interval);
extern void hidd_pm_inact_timeout (TIMER_LIST_ENT *p_tle);

/******************************************************************************
** Main Control Block
*******************************************************************************/
extern tHID_DEV_CTB  hd_cb;

#ifdef __cplusplus
}
#endif

#endif

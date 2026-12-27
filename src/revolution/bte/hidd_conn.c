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
 *  This file contains the connection interface functions of the HID device
 *
 ******************************************************************************/

#include "bt_target.h"
#include "hidd_api.h"
#include "hidd_int.h"

/*******************************************************************************
**
** Function         hidd_conn_initiate
**
** Description      This function is called by the management to create a connection.
**
**
** Returns          tHID_STATUS
**
*******************************************************************************/
tHID_STATUS hidd_conn_initiate (void)
{
    tHID_CONN *p_hcon = &hd_cb.conn;

    HIDD_TRACE_EVENT0("HID - Originate started");

    /* We are the originator of this connection */
    p_hcon->ctrl_cid = 0;
    p_hcon->intr_cid = 0;
    p_hcon->conn_flags = HID_CONN_FLAGS_IS_ORIG;

    /* Check if L2CAP started the connection process */
    if ((p_hcon->ctrl_cid = L2CA_ConnectReq(HID_PSM_CONTROL, hd_cb.host_addr)) == 0)
    {
        HIDD_TRACE_WARNING0("HID - Originate failed");
        return HID_ERR_L2CAP_FAILED;
    }

    /* Transition to the next appropriate state, waiting for connection confirm on control channel. */
    p_hcon->conn_state = HID_CONN_STATE_CONNECTING_CTRL;

    return HID_SUCCESS;
}

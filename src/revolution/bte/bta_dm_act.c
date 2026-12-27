/******************************************************************************
 *
 *  Copyright (C) 2003-2012 Broadcom Corporation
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
 *  This file contains the action functions for device manager state
 *  machine.
 *
 ******************************************************************************/

#include "bt_target.h"
#include "bt_types.h"
#include "gki.h"
#include "bd.h"
#include "bta_sys.h"
#include "bta_sys_int.h"
#include "bta_api.h"
#include "bta_dm_int.h"
#include "bta_dm_co.h"
#include "btm_api.h"
#include "btm_int.h"
#include "btu.h"
#include "l2c_api.h"
#include "wbt_ext.h"
#include "sdp_api.h"

#include <cstring>

static void bta_dm_service_search_remname_cback (BD_ADDR bd_addr, DEV_CLASS dc, tBTM_BD_NAME bd_name);
static void bta_dm_inq_results_cb (tBTM_INQ_RESULTS *p_inq);
static void bta_dm_inq_cmpl_cb (void * p_result);
static void bta_dm_remname_cback (tBTM_REMOTE_DEV_NAME *p_remote_name);
static void bta_dm_disc_remname_cback (tBTM_REMOTE_DEV_NAME *p_remote_name);
static void bta_dm_find_services ( BD_ADDR bd_addr);
static void bta_dm_discover_next_device(void);
static void bta_dm_sdp_callback (UINT16 sdp_status);
static UINT8 bta_dm_authorize_cback (BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, UINT8 *service_name, UINT8 service_id, BOOLEAN is_originator);
static UINT8 bta_dm_pin_cback (BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name);
UINT8 bta_dm_link_key_request_cback (BD_ADDR bd_addr, LINK_KEY key);
static UINT8 bta_dm_new_link_key_cback(BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, LINK_KEY key, UINT8 key_type);
static UINT8 bta_dm_authentication_complete_cback(BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, int result);
static void bta_dm_local_addr_cback(void *p_addr);
static void bta_dm_acl_change_cback(BD_ADDR p_bda, DEV_CLASS p_dc, BD_NAME p_bdn, BD_FEATURES features, BOOLEAN is_new);
static void bta_dm_rssi_cback (tBTM_RSSI_RESULTS *p_result);
static void bta_dm_link_quality_cback (tBTM_LINK_QUALITY_RESULTS *p_result);
static void bta_dm_rm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr);
static void bta_dm_compress_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr);
static BOOLEAN bta_dm_l2cap_server_compress_cback(BD_ADDR bd_addr, UINT32 param2, UINT32 param3, UINT32 param4, UINT32 param5,
                                                  UINT32 param6, UINT32 param7, UINT8 **memory_p, UINT32 *memory_size);
static void bta_dm_signal_strength_timer_cback (void *p_tle);
static void bta_dm_search_timer_cback (void *p_tle);
static void bta_dm_disable_timer_cback (void *p_tle);
static void bta_dm_disable_conn_down_timer_cback (void *p_tle);
static void bta_dm_reset_complete (void *param);

static char *bta_dm_get_remname(void);

const UINT16 bta_service_id_to_uuid_lkup_tbl [BTA_MAX_SERVICE_ID] =
{
    UUID_SERVCLASS_PNP_INFORMATION,         /* Reserved */
    UUID_SERVCLASS_SERIAL_PORT,             /* BTA_SPP_SERVICE_ID */
    UUID_SERVCLASS_DIALUP_NETWORKING,       /* BTA_DUN_SERVICE_ID */
    UUID_SERVCLASS_FAX,                     /* BTA_FAX_SERVICE_ID */
    UUID_SERVCLASS_LAN_ACCESS_USING_PPP,    /* BTA_LAP_SERVICE_ID */
    UUID_SERVCLASS_HEADSET,                 /* BTA_HSP_SERVICE_ID */
    UUID_SERVCLASS_HF_HANDSFREE,            /* BTA_HFP_SERVICE_ID */
    UUID_SERVCLASS_OBEX_OBJECT_PUSH,        /* BTA_OPP_SERVICE_ID */
    UUID_SERVCLASS_OBEX_FILE_TRANSFER,      /* BTA_FTP_SERVICE_ID */
    UUID_SERVCLASS_CORDLESS_TELEPHONY,      /* BTA_CTP_SERVICE_ID */
    UUID_SERVCLASS_INTERCOM,                /* BTA_ICP_SERVICE_ID */
    UUID_SERVCLASS_IRMC_SYNC,               /* BTA_SYNC_SERVICE_ID */
    UUID_SERVCLASS_DIRECT_PRINTING,         /* BTA_BPP_SERVICE_ID */
    UUID_SERVCLASS_IMAGING_RESPONDER,       /* BTA_BIP_SERVICE_ID */
    UUID_SERVCLASS_PANU,                    /* BTA_PANU_SERVICE_ID */
    UUID_SERVCLASS_NAP,                     /* BTA_NAP_SERVICE_ID */
    UUID_SERVCLASS_GN,                      /* BTA_GN_SERVICE_ID */
    UUID_SERVCLASS_SAP,                     /* BTA_SAP_SERVICE_ID */
    UUID_SERVCLASS_AUDIO_SINK,              /* BTA_A2DP_SERVICE_ID */
    UUID_SERVCLASS_AV_REMOTE_CONTROL,       /* BTA_AVRCP_SERVICE_ID */
    UUID_SERVCLASS_HUMAN_INTERFACE,         /* BTA_HID_SERVICE_ID */
    UUID_SERVCLASS_VIDEO_SINK,              /* BTA_VDP_SERVICE_ID */
    UUID_SERVCLASS_PBAP_PSE                 /* BTA_PBAP_SERVICE_ID */
};

/* bta service id to security service id mapping */
const UINT32 bta_service_id_to_btm_srv_id_lkup_tbl [BTA_MAX_SERVICE_ID] =
{
    0,                                      /* Reserved */
    BTM_SEC_SERVICE_SERIAL_PORT,            /* BTA_SPP_SERVICE_ID */
    BTM_SEC_SERVICE_DUN,                    /* BTA_DUN_SERVICE_ID */
    BTM_SEC_SERVICE_FAX,                    /* BTA_FAX_SERVICE_ID */
    BTM_SEC_SERVICE_LAN_ACCESS,             /* BTA_LAP_SERVICE_ID */
    BTM_SEC_SERVICE_HEADSET_AG,             /* BTA_HSP_SERVICE_ID */
    BTM_SEC_SERVICE_AG_HANDSFREE,           /* BTA_HFP_SERVICE_ID */
    BTM_SEC_SERVICE_OBEX,                   /* BTA_OPP_SERVICE_ID */
    BTM_SEC_SERVICE_OBEX_FTP,               /* BTA_FTP_SERVICE_ID */
    BTM_SEC_SERVICE_CORDLESS,               /* BTA_CTP_SERVICE_ID */
    BTM_SEC_SERVICE_INTERCOM,               /* BTA_ICP_SERVICE_ID */
    BTM_SEC_SERVICE_IRMC_SYNC,              /* BTA_SYNC_SERVICE_ID */
    BTM_SEC_SERVICE_BPP_JOB,                /* BTA_BPP_SERVICE_ID */
    BTM_SEC_SERVICE_BIP,                    /* BTA_BIP_SERVICE_ID */
    BTM_SEC_SERVICE_BNEP_PANU,              /* BTA_PANU_SERVICE_ID */
    BTM_SEC_SERVICE_BNEP_NAP,               /* BTA_NAP_SERVICE_ID */
    BTM_SEC_SERVICE_BNEP_GN,                /* BTA_GN_SERVICE_ID */
    BTM_SEC_SERVICE_SAP,                    /* BTA_SAP_SERVICE_ID */
    BTM_SEC_SERVICE_AVDTP,                  /* BTA_A2DP_SERVICE_ID */
    BTM_SEC_SERVICE_AVCTP,                  /* BTA_AVRCP_SERVICE_ID */
    BTM_SEC_SERVICE_HID_SEC_CTRL,          /* BTA_HID_SERVICE_ID */
    BTM_SEC_SERVICE_AVDTP,                  /* BTA_VDP_SERVICE_ID */
    BTM_SEC_SERVICE_PBAP                    /* BTA_PBAP_SERVICE_ID */
};

/* bta security callback */
const tBTM_APPL_INFO bta_security =
{
    &bta_dm_authorize_cback,
    &bta_dm_pin_cback,
    &bta_dm_new_link_key_cback,
    &bta_dm_link_key_request_cback,
    &bta_dm_authentication_complete_cback,
    NULL
};

/* TLE timer interval, in milliseconds */
#define BTA_DM_DISABLE_CONN_DOWN_TIMER_MS   1000    /* from the last closed link to the disable event */
#define BTA_DM_DISABLE_TIMER_MS             5000    /* how long the links have to close */
#define BTA_DM_SEARCH_TIMER_MS              3000    /* how long the link of a searched device has to close */

/* a remote name request may take this much longer than the page timeout, in milliseconds */
#define BTA_DM_RMT_NAME_EXTRA_MS            100
#define BTA_DM_RMT_NAME_MAX_PAGE_MS         30000

/* services whose data is compressed, one entry for each entry of bta_dm_compress_cfg */
#define BTA_DM_NUM_COMPRESS_SRVCS           5

tBTA_DM_SRVCS bta_dm_compress_srvcs[BTA_DM_NUM_COMPRESS_SRVCS];


/*******************************************************************************
**
** Function         bta_dm_enable
**
** Description      Initialises the BT device manager
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_enable(tBTA_DM_MSG *p_data)
{
    DEV_CLASS   dev_class;

    memset(&bta_dm_search_cb, 0x00, sizeof(bta_dm_search_cb));
    memset(&bta_dm_conn_srvcs, 0x00, sizeof(bta_dm_conn_srvcs));

    memcpy(dev_class, bta_dm_cfg.dev_class, sizeof(dev_class));
    BTM_SetDeviceClass (dev_class);

    /* save security callback */
    bta_dm_cb.p_sec_cback = p_data->enable.p_sec_cback;

    BTM_SecRegister((tBTM_APPL_INFO*)&bta_security);
    BTM_SetDefaultLinkSuperTout(bta_dm_cfg.link_timeout);
    BTM_WritePageTimeout(bta_dm_cfg.page_timeout);
    BTM_SetDefaultLinkPolicy(bta_dm_cfg.policy_settings);
    BTM_AclRegisterForChanges(bta_dm_acl_change_cback);

    /* the enable event is sent when the address is known */
    BTM_ReadLocalDeviceAddr (bta_dm_local_addr_cback);

    bta_sys_rm_register((tBTA_SYS_CONN_CBACK*)bta_dm_rm_cback);
    bta_sys_compress_register((tBTA_SYS_CONN_CBACK*)bta_dm_compress_cback);

    /* initialize bluetooth low power manager */
    bta_dm_init_pm();

    memset(bta_dm_compress_srvcs, 0x00, sizeof(bta_dm_compress_srvcs));
    bta_sys_compress_register((tBTA_SYS_CONN_CBACK*)bta_dm_compress_cback);
    L2CA_RegisterCompression((void *)bta_dm_l2cap_server_compress_cback, NULL);

    WBT_ExtCreateRecord();
}

/*******************************************************************************
**
** Function         bta_dm_disable
**
** Description      Disables the BT device manager
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_disable (tBTA_DM_MSG *p_data)
{
    /* Set l2cap idle timeout to 0 (so BTE immediately disconnects ACL link after last channel is closed) */
    L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 0);

    /* disable all active subsystems */
    bta_sys_disable();

    BTM_SetDiscoverability(BTM_NON_DISCOVERABLE, 0, 0);
    BTM_SetConnectability(BTM_NON_CONNECTABLE, 0, 0);

    bta_dm_disable_pm();

    if(BTM_GetNumAclLinks()==0)
    {
        /* time to let the last transactions finish */
        bta_dm_cb.disable_timer.p_cback = (TIMER_CBACK*)&bta_dm_disable_conn_down_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, BTA_DM_DISABLE_CONN_DOWN_TIMER_MS);
    }
    else
    {
        bta_dm_cb.disabling = TRUE;
        bta_dm_cb.disable_timer.p_cback = (TIMER_CBACK*)&bta_dm_disable_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, BTA_DM_DISABLE_TIMER_MS);
    }
}

/*******************************************************************************
**
** Function         bta_dm_disable_timer_cback
**
** Description      Called if the disable timer expires
**                  Used to close ACL connections which are still active
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_disable_timer_cback (void *p_tle)
{
    UINT8 i;

    APPL_TRACE_EVENT0(" bta_dm_disable_timer_cback  ");

    if(BTM_GetNumAclLinks() && !bta_dm_cb.keep_acl)
    {
        for(i=0; i<bta_dm_cb.device_list.count; i++)
        {
            btm_remove_acl(bta_dm_cb.device_list.peer_device[i].peer_bdaddr);
        }
    }
    else
    {
        bta_dm_cb.disabling = FALSE;
        bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
    }
}

/*******************************************************************************
**
** Function         bta_dm_set_dev_name
**
** Description      Sets local device name
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_set_dev_name (tBTA_DM_MSG *p_data)
{
    BTM_SetLocalDeviceName(p_data->set_name.name);
}

/*******************************************************************************
**
** Function         bta_dm_set_visibility
**
** Description      Sets discoverability and connectability
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_set_visibility(tBTA_DM_MSG *p_data)
{
    /* set modes for Discoverability and connectability */
    BTM_SetDiscoverability(p_data->set_visibility.disc_mode, 0, 0);
    BTM_SetConnectability(p_data->set_visibility.conn_mode, 0, 0);
}

/*******************************************************************************
**
** Function         bta_dm_bond
**
** Description      Bonds with peer device
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_bond (tBTA_DM_MSG *p_data)
{
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->bond.bd_addr);

    if(current_trusted_mask)
    {
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    }
    else
    {
        memset(trusted_mask, 0, sizeof(trusted_mask));
    }

    BTM_SecBond(p_data->bond.bd_addr, p_data->bond.pin_len, p_data->bond.p_pin, trusted_mask);
}

/*******************************************************************************
**
** Function         bta_dm_pin_reply
**
** Description      Send the pin_reply to a request from BTM
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_pin_reply (tBTA_DM_MSG *p_data)
{
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->pin_reply.bd_addr);

    if(current_trusted_mask)
    {
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    }
    else
    {
        memset(trusted_mask, 0, sizeof(trusted_mask));
    }

    if(p_data->pin_reply.accept)
    {
        BTM_PINCodeReply(p_data->pin_reply.bd_addr, BTM_SUCCESS, p_data->pin_reply.pin_len, p_data->pin_reply.p_pin, trusted_mask );
    }
    else
    {
        BTM_PINCodeReply(p_data->pin_reply.bd_addr, BTM_NOT_AUTHORIZED, 0, NULL, trusted_mask );
    }
}

/*******************************************************************************
**
** Function         bta_dm_auth_reply
**
** Description      Send the authorization reply to a request from BTM
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_auth_reply (tBTA_DM_MSG *p_data)
{
    UINT32 trusted_mask[BTM_SEC_SERVICE_ARRAY_SIZE];
    UINT32 *current_trusted_mask;

    current_trusted_mask = btm_read_trusted_mask(p_data->auth_reply.bd_addr);

    if(current_trusted_mask)
    {
        memcpy(trusted_mask, current_trusted_mask, sizeof(trusted_mask));
    }
    else
    {
        memset(trusted_mask, 0, sizeof(trusted_mask));
    }

    if(p_data->auth_reply.response != BTA_DM_NOT_AUTH)
    {
        if(p_data->auth_reply.response == BTA_DM_AUTH_PERM)
        {
            if(p_data->auth_reply.service <= BTA_MAX_SERVICE_ID)
            {
                /* convert BTA service id to BTM mask */
                BTM_SEC_SET_SERVICE(trusted_mask, bta_service_id_to_btm_srv_id_lkup_tbl[p_data->auth_reply.service]);
            }
        }

        BTM_DeviceAuthorized(p_data->auth_reply.bd_addr, BTM_SUCCESS, trusted_mask);
    }
    else
    {
        BTM_DeviceAuthorized(p_data->auth_reply.bd_addr, BTM_NOT_AUTHORIZED, trusted_mask);
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_start
**
** Description      Starts an inquiry
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_start (tBTA_DM_MSG *p_data)
{
    BTM_ClearInqDb(NULL);

    /* save search params */
    bta_dm_search_cb.p_search_cback = p_data->search.p_cback;
    bta_dm_search_cb.services = p_data->search.services;

    BTM_StartInquiry( (tBTM_INQ_PARMS*)&p_data->search.inq_params,
                       bta_dm_inq_results_cb,
                       (tBTM_CMPL_CB*) bta_dm_inq_cmpl_cb);
}

/*******************************************************************************
**
** Function         bta_dm_search_cancel
**
** Description      Cancels an ongoing search for devices
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_cancel (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG * p_msg;

    BTM_ClearInqDb(NULL);

    if(BTM_IsInquiryActive())
    {
        BTM_CancelInquiry();
        bta_dm_search_cb.p_search_cback(BTA_DM_SEARCH_CANCEL_CMPL_EVT, NULL);

        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }
    /* If no Service Search going on then issue cancel remote name in case it is active */
    else if (!bta_dm_search_cb.services)
    {
        BTM_CancelRemoteDeviceName();
    }
}

/*******************************************************************************
**
** Function         bta_dm_send_empty_name
**
** Description      Sends the event of a remote name with an empty name, when the
**                  name can not be read
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_send_empty_name (BD_ADDR bd_addr)
{
    tBTA_DM_MSG * p_msg;

    if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
    {
        bdcpy(p_msg->rem_name.result.disc_res.bd_addr, bd_addr);
        p_msg->rem_name.result.disc_res.bd_name[0] = 0;
        p_msg->hdr.event = BTA_DM_REMT_NAME_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_discover
**
** Description      Discovers services on a remote device
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_discover (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG * p_msg;

    /* save the search condition */
    bta_dm_search_cb.p_search_cback = p_data->discover.p_cback;
    bta_dm_search_cb.services = p_data->discover.services;
    bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
    bta_dm_search_cb.service_index = 0;
    bta_dm_search_cb.services_found = 0;
    bta_dm_search_cb.peer_name[0] = 0;

    BTM_SecAddRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);

    bdcpy(bta_dm_search_cb.peer_bdaddr, p_data->discover.bd_addr);

    if(bta_dm_search_cb.services)
    {
        bta_dm_find_services(bta_dm_search_cb.peer_bdaddr);
        return;
    }

    /* only the name is asked for */
    if(btm_cb.devcb.page_timeout < BTA_DM_RMT_NAME_MAX_PAGE_MS)
    {
        bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT, btm_cb.devcb.page_timeout + BTA_DM_RMT_NAME_EXTRA_MS);
    }

    if(BTM_ReadRemoteDeviceName(bta_dm_search_cb.peer_bdaddr, (tBTM_CMPL_CB *) bta_dm_disc_remname_cback) != BTM_CMD_STARTED)
    {
        bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
        bta_dm_send_empty_name(bta_dm_search_cb.peer_bdaddr);
    }
}

/*******************************************************************************
**
** Function         bta_dm_inq_cmpl
**
** Description      Process the inquiry complete event from BTM
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_inq_cmpl (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG    *p_msg;
    tBTA_DM_SEARCH  result;
    tBTA_DM_SEARCH  data;
    BOOLEAN         done = TRUE;

    if((bta_dm_search_cb.p_btm_inq_info = BTM_InqDbFirst()) != NULL)
    {
        done = FALSE;

        if(bta_dm_search_cb.services)
        {
            /* start service discovery on the first device */
            if(BTM_IsAclConnectionUp(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr))
                bta_dm_search_cb.wait_disc = FALSE;
            else
                bta_dm_search_cb.wait_disc = TRUE;

            bta_dm_search_cb.sdp_results = FALSE;
            BTM_SecAddRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);
            bta_dm_search_cb.service_index = 0;
            bta_dm_search_cb.services_found = 0;
            bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
            bta_dm_search_cb.peer_name[0] = 0;
            bdcpy(bta_dm_search_cb.peer_bdaddr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
            bta_dm_find_services(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        }
        else
        {
            done = TRUE;

            while(bta_dm_search_cb.p_btm_inq_info != NULL)
            {
                /* if name is already known */
                if(bta_dm_search_cb.p_btm_inq_info->appl_knows_rem_name)
                {
                    bdcpy(data.disc_res.bd_addr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
                    data.disc_res.bd_name[0] = 0;
                    data.disc_res.services = 0;
                    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &data);
                }
                else
                {
                    if(btm_cb.devcb.page_timeout < BTA_DM_RMT_NAME_MAX_PAGE_MS)
                    {
                        bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT, btm_cb.devcb.page_timeout + BTA_DM_RMT_NAME_EXTRA_MS);
                    }

                    if(BTM_ReadRemoteDeviceName(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr, (tBTM_CMPL_CB *) bta_dm_remname_cback) != BTM_CMD_STARTED)
                    {
                        bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
                        bta_dm_send_empty_name(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
                    }

                    done = FALSE;
                    break;
                }

                bta_dm_search_cb.p_btm_inq_info = BTM_InqDbNext(bta_dm_search_cb.p_btm_inq_info);
            }
        }
    }

    /* no more devices */
    if(done)
    {
        bta_dm_search_cb.services = 0;

        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }

    result.inq_cmpl.num_resps = p_data->inq_cmpl.num;
    bta_dm_search_cb.p_search_cback(BTA_DM_INQ_CMPL_EVT, &result);
}

/*******************************************************************************
**
** Function         bta_dm_rmt_name
**
** Description      Process the remote name result from BTM
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_rmt_name (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG    *p_msg;
    tBTA_DM_SEARCH  data;
    BOOLEAN         done = TRUE;

    while((bta_dm_search_cb.p_btm_inq_info = BTM_InqDbNext(bta_dm_search_cb.p_btm_inq_info)) != NULL)
    {
        /* if name is already known */
        if(bta_dm_search_cb.p_btm_inq_info->appl_knows_rem_name)
        {
            bdcpy(data.disc_res.bd_addr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
            data.disc_res.bd_name[0] = 0;
            data.disc_res.services = 0;
            bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &data);
        }
        else
        {
            if(btm_cb.devcb.page_timeout < BTA_DM_RMT_NAME_MAX_PAGE_MS)
            {
                bta_sys_start_timer(&bta_dm_search_cb.rmt_name_timer, BTA_DM_REMT_NAME_TOUT_EVT, btm_cb.devcb.page_timeout + BTA_DM_RMT_NAME_EXTRA_MS);
            }

            if(BTM_ReadRemoteDeviceName(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr, (tBTM_CMPL_CB *) bta_dm_remname_cback) != BTM_CMD_STARTED)
            {
                bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);
                bta_dm_send_empty_name(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
            }

            done = FALSE;
            break;
        }
    }

    /* no more devices */
    if(done)
    {
        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }

    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->rem_name.result);
}

/*******************************************************************************
**
** Function         bta_dm_disc_rmt_name
**
** Description      Process the remote name result from BTM when application
**                  wants to find the name for a bdaddr
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_disc_rmt_name (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG    *p_msg;

    if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
    {
        p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
        bta_sys_sendmsg(p_msg);
    }

    p_data->rem_name.result.disc_res.services = 0;
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->rem_name.result);
}

/*******************************************************************************
**
** Function         bta_dm_sdp_result
**
** Description      Process the discovery result from sdp
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_sdp_result (tBTA_DM_MSG *p_data)
{
    tSDP_DISC_REC   *p_sdp_rec = NULL;
    tBTA_DM_MSG     *p_msg;
    BOOLEAN          found = FALSE;
    UINT16           service;

    if((p_data->sdp_event.sdp_result == SDP_SUCCESS)
        || (p_data->sdp_event.sdp_result == SDP_NO_RECS_MATCH)
        || (p_data->sdp_event.sdp_result == SDP_DB_FULL))
    {
        service = bta_service_id_to_uuid_lkup_tbl[bta_dm_search_cb.service_index-1];

        /* SDP_DB_FULL means some records with the
           required attributes were received */
        if((p_data->sdp_event.sdp_result == SDP_DB_FULL)
            || ((p_sdp_rec = SDP_FindServiceInDb(bta_dm_search_cb.p_sdp_db, service, NULL)) != NULL))
        {
            if(service == UUID_SERVCLASS_PNP_INFORMATION)
            {
                /* only the devices with the WIDCOMM extensions have this attribute */
                if((p_sdp_rec != NULL) && (SDP_FindAttributeInRec(p_sdp_rec, WBT_ATTR_ID_EXT) != NULL))
                {
                    found = TRUE;
                }
            }
            else
            {
                found = TRUE;
            }

            if(found)
            {
                bta_dm_search_cb.services_found |=
                    (tBTA_SERVICE_MASK)(BTA_SERVICE_ID_TO_SERVICE_MASK(bta_dm_search_cb.service_index-1));
            }
        }

        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;

        /* if there are more services to search for */
        if(bta_dm_search_cb.services_to_search)
        {
            bta_dm_find_services(bta_dm_search_cb.peer_bdaddr);
            return;
        }

        /* callbacks */
        /* start next bd_addr if necessary */
        BTM_SecDeleteRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);

        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
            p_msg->disc_result.result.disc_res.result = BTA_SUCCESS;
            p_msg->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
            bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            strncpy((char*)p_msg->disc_result.result.disc_res.bd_name, bta_dm_get_remname(), BTA_DM_NAME_LEN);

            bta_sys_sendmsg(p_msg);
        }
    }
    else
    {
        /* conn failed. No need for timer */
        if((p_data->sdp_event.sdp_result == SDP_CONN_FAILED)
            || (p_data->sdp_event.sdp_result == SDP_SECURITY_ERR)
            || (p_data->sdp_event.sdp_result == SDP_CONN_REJECTED))
        {
            bta_dm_search_cb.wait_disc = FALSE;
        }

        /* not able to connect go to next device */
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;

        BTM_SecDeleteRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);

        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
            p_msg->disc_result.result.disc_res.result = BTA_FAILURE;
            p_msg->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
            bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            strncpy((char*)p_msg->disc_result.result.disc_res.bd_name, bta_dm_get_remname(), BTA_DM_NAME_LEN);

            bta_sys_sendmsg(p_msg);
        }
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_cmpl
**
** Description      Sends event to application
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_cmpl (tBTA_DM_MSG *p_data)
{
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_CMPL_EVT, NULL);
}

/*******************************************************************************
**
** Function         bta_dm_disc_result
**
** Description      Service discovery result when discovering services on a device
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_disc_result (tBTA_DM_MSG *p_data)
{
    tBTA_DM_MSG    *p_msg;

    /* send result back to app */
    bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->disc_result.result);

    if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
    {
        p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_result
**
** Description      Service discovery result while searching for devices
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_result (tBTA_DM_MSG *p_data)
{
    /* call back if the device has one of the services that application is searching */
    if(p_data->disc_result.result.disc_res.services)
    {
        bta_dm_search_cb.p_search_cback(BTA_DM_DISC_RES_EVT, &p_data->disc_result.result);
    }

    /* if searching did not initiate to create link */
    if(!bta_dm_search_cb.wait_disc )
    {
        bta_dm_search_cb.wait_disc = FALSE;
        bta_dm_discover_next_device();
    }
    else
    {
        /* wait until link is disconnected or timeout */
        bta_dm_search_cb.sdp_results = TRUE;
        bta_dm_search_cb.search_timer.p_cback = (TIMER_CBACK*)&bta_dm_search_timer_cback;
        bta_sys_start_timer(&bta_dm_search_cb.search_timer, 0, BTA_DM_SEARCH_TIMER_MS);
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_timer_cback
**
** Description      Called when ACL disconnect time is over
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_search_timer_cback (void *p_tle)
{
    APPL_TRACE_EVENT0(" bta_dm_search_timer_cback  ");
    bta_dm_search_cb.wait_disc = FALSE;

    /* proceed with next device */
    bta_dm_discover_next_device();
}

/*******************************************************************************
**
** Function         bta_dm_free_sdp_db
**
** Description      Frees SDP data base
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_free_sdp_db (tBTA_DM_MSG *p_data)
{
    if(bta_dm_search_cb.p_sdp_db)
    {
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
    }
}

/*******************************************************************************
**
** Function         bta_dm_queue_search
**
** Description      Queues search command while search is being cancelled
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_queue_search (tBTA_DM_MSG *p_data)
{
    bta_dm_search_cb.p_search_queue = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_API_SEARCH));
    memcpy(bta_dm_search_cb.p_search_queue, p_data, sizeof(tBTA_DM_API_SEARCH));
}

/*******************************************************************************
**
** Function         bta_dm_queue_disc
**
** Description      Queues discovery command while search is being cancelled
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_queue_disc (tBTA_DM_MSG *p_data)
{
    bta_dm_search_cb.p_search_queue = (tBTA_DM_MSG *)GKI_getbuf(sizeof(tBTA_DM_API_DISCOVER));
    memcpy(bta_dm_search_cb.p_search_queue, p_data, sizeof(tBTA_DM_API_DISCOVER));
}

/*******************************************************************************
**
** Function         bta_dm_search_clear_queue
**
** Description      Clears the queue if API search cancel is called
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_clear_queue (tBTA_DM_MSG *p_data)
{
    if(bta_dm_search_cb.p_search_queue)
    {
        GKI_freebuf(bta_dm_search_cb.p_search_queue);
        bta_dm_search_cb.p_search_queue = NULL;
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_cancel_cmpl
**
** Description      Search cancel is complete
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_cancel_cmpl (tBTA_DM_MSG *p_data)
{
    if(bta_dm_search_cb.p_search_queue)
    {
        bta_sys_sendmsg(bta_dm_search_cb.p_search_queue);
        bta_dm_search_cb.p_search_queue = NULL;
    }
}

/*******************************************************************************
**
** Function         bta_dm_search_cancel_transac_cmpl
**
** Description      Current Service Discovery or remote name procedure is
**                  completed after search cancellation
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_cancel_transac_cmpl(tBTA_DM_MSG *p_data)
{
    if(bta_dm_search_cb.p_sdp_db)
    {
        GKI_freebuf(bta_dm_search_cb.p_sdp_db);
        bta_dm_search_cb.p_sdp_db = NULL;
    }

    bta_dm_search_cb.p_search_cback(BTA_DM_SEARCH_CANCEL_CMPL_EVT, NULL);
}

/*******************************************************************************
**
** Function         bta_dm_search_cancel_notify
**
** Description      Notify application that search has been cancelled
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_search_cancel_notify (tBTA_DM_MSG *p_data)
{
    bta_dm_search_cb.p_search_cback(BTA_DM_SEARCH_CANCEL_CMPL_EVT, NULL);
}

/*******************************************************************************
**
** Function         bta_dm_find_services
**
** Description      Starts discovery on a device
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_find_services ( BD_ADDR bd_addr)
{
    tSDP_UUID       uuid;
    UINT16          attr_list[] = {ATTR_ID_SERVICE_CLASS_ID_LIST, WBT_ATTR_ID_EXT};
    UINT16          num_attrs = 1;
    tBTA_DM_MSG     *p_msg;

    while(bta_dm_search_cb.service_index < BTA_MAX_SERVICE_ID)
    {
        if( bta_dm_search_cb.services_to_search
            & (tBTA_SERVICE_MASK)(BTA_SERVICE_ID_TO_SERVICE_MASK(bta_dm_search_cb.service_index)))
        {
            if((bta_dm_search_cb.p_sdp_db = (tSDP_DISCOVERY_DB *)GKI_getbuf(BTA_DM_SDP_DB_SIZE)) != NULL)
            {
                /* try to search all services by search based on L2CAP UUID */
                bta_dm_search_cb.services_to_search &=
                    (tBTA_SERVICE_MASK)(~(BTA_SERVICE_ID_TO_SERVICE_MASK(bta_dm_search_cb.service_index)));
                uuid.len = LEN_UUID_16;
                uuid.uu.uuid16 = bta_service_id_to_uuid_lkup_tbl[bta_dm_search_cb.service_index];

                if(uuid.uu.uuid16 == UUID_SERVCLASS_PNP_INFORMATION)
                {
                    num_attrs = 2;
                }

                SDP_InitDiscoveryDb (bta_dm_search_cb.p_sdp_db, BTA_DM_SDP_DB_SIZE, 1, &uuid, num_attrs, attr_list);

                if (!SDP_ServiceSearchAttributeRequest (bd_addr, bta_dm_search_cb.p_sdp_db, &bta_dm_sdp_callback))
                {
                    /* if discovery not successful with this device
                       proceed to next one */
                    GKI_freebuf(bta_dm_search_cb.p_sdp_db);
                    bta_dm_search_cb.p_sdp_db = NULL;
                    bta_dm_search_cb.service_index = BTA_MAX_SERVICE_ID;
                }
                else
                {
                    bta_dm_search_cb.service_index++;
                    return;
                }
            }
        }

        bta_dm_search_cb.service_index++;
    }

    /* no more services to be discovered */
    if(bta_dm_search_cb.service_index >= BTA_MAX_SERVICE_ID)
    {
        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_DISCOVERY_RESULT_EVT;
            p_msg->disc_result.result.disc_res.services = bta_dm_search_cb.services_found;
            bdcpy(p_msg->disc_result.result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
            strncpy((char*)p_msg->disc_result.result.disc_res.bd_name, bta_dm_get_remname(), BTA_DM_NAME_LEN);

            bta_sys_sendmsg(p_msg);
        }
    }
}

/*******************************************************************************
**
** Function         bta_dm_discover_next_device
**
** Description      Starts discovery on the next device in Inquiry data base
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_discover_next_device(void)
{
    tBTA_DM_MSG    *p_msg;

    /* searching next device on inquiry result */
    if((bta_dm_search_cb.p_btm_inq_info = BTM_InqDbNext(bta_dm_search_cb.p_btm_inq_info)) != NULL)
    {
        if(BTM_IsAclConnectionUp(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr))
            bta_dm_search_cb.wait_disc = FALSE;
        else
            bta_dm_search_cb.wait_disc = TRUE;

        bta_dm_search_cb.sdp_results = FALSE;
        BTM_SecAddRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);
        bta_dm_search_cb.service_index = 0;
        bta_dm_search_cb.services_found = 0;
        bta_dm_search_cb.peer_name[0] = 0;
        bta_dm_search_cb.services_to_search = bta_dm_search_cb.services;
        bdcpy(bta_dm_search_cb.peer_bdaddr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        bta_dm_find_services(bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
    }
    else
    {
        bta_dm_search_cb.services = 0;

        /* no devices, search complete */
        if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
        {
            p_msg->hdr.event = BTA_DM_SEARCH_CMPL_EVT;
            bta_sys_sendmsg(p_msg);
        }
    }
}

/*******************************************************************************
**
** Function         bta_dm_sdp_callback
**
** Description      Callback from sdp with discovery status
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_sdp_callback (UINT16 sdp_status)
{
    tBTA_DM_SDP_RESULT * p_msg;

    if ((p_msg = (tBTA_DM_SDP_RESULT *) GKI_getbuf(sizeof(tBTA_DM_SDP_RESULT))) != NULL)
    {
        p_msg->hdr.event = BTA_DM_SDP_RESULT_EVT;
        p_msg->sdp_result = sdp_status;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_inq_results_cb
**
** Description      Inquiry results callback from BTM
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_inq_results_cb (tBTM_INQ_RESULTS *p_inq)
{
    tBTA_DM_SEARCH     result;
    tBTM_INQ_INFO      *p_inq_info;

    bdcpy(result.inq_res.bd_addr, p_inq->remote_bd_addr);
    memcpy(result.inq_res.dev_class, p_inq->dev_class, DEV_CLASS_LEN);
    result.inq_res.rssi = p_inq->rssi;

    if((p_inq_info = BTM_InqDbRead(p_inq->remote_bd_addr)) != NULL)
    {
        /* initialize remt_name_not_required to FALSE so that we get the name by default */
        result.inq_res.remt_name_not_required = FALSE;
    }

    bta_dm_search_cb.p_search_cback(BTA_DM_INQ_RES_EVT, &result);

    if(p_inq_info)
    {
        /* application indicates if it knows the remote name, inside the callback
         copy that to the inquiry data base*/
        p_inq_info->appl_knows_rem_name = result.inq_res.remt_name_not_required;
    }
}

/*******************************************************************************
**
** Function         bta_dm_inq_cmpl_cb
**
** Description      Inquiry complete callback from BTM
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_inq_cmpl_cb (void * p_result)
{
    tBTA_DM_MSG * p_msg;

    if ((p_msg = (tBTA_DM_MSG *) GKI_getbuf(sizeof(tBTA_DM_MSG))) != NULL)
    {
        p_msg->inq_cmpl.hdr.event = BTA_DM_INQUIRY_CMPL_EVT;
        p_msg->inq_cmpl.num = ((tBTM_INQUIRY_CMPL *)p_result)->num_resp;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_service_search_remname_cback
**
** Description      Remote name call back from BTM during service discovery
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_service_search_remname_cback (BD_ADDR bd_addr, DEV_CLASS dc, tBTM_BD_NAME bd_name)
{
    strncpy(bta_dm_search_cb.peer_name, (char*)bd_name, BTA_DM_NAME_LEN-1);
    BTM_SecDeleteRmtNameNotifyCallback(&bta_dm_service_search_remname_cback);
}

/*******************************************************************************
**
** Function         bta_dm_remname_cback
**
** Description      Remote name complete call back from BTM while searching for
**                  devices
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_remname_cback (tBTM_REMOTE_DEV_NAME *p_remote_name)
{
    tBTA_DM_REM_NAME * p_msg;

    bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);

    if ((p_msg = (tBTA_DM_REM_NAME *) GKI_getbuf(sizeof(tBTA_DM_REM_NAME))) != NULL)
    {
        bdcpy (p_msg->result.disc_res.bd_addr, bta_dm_search_cb.p_btm_inq_info->results.remote_bd_addr);
        strncpy((char*)p_msg->result.disc_res.bd_name, (char*)p_remote_name->remote_bd_name, BTA_DM_NAME_LEN);
        p_msg->hdr.event = BTA_DM_REMT_NAME_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_disc_remname_cback
**
** Description      Remote name complete call back from BTM when application
**                  wants to find the name for a bdaddr
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_disc_remname_cback (tBTM_REMOTE_DEV_NAME *p_remote_name)
{
    tBTA_DM_REM_NAME * p_msg;

    bta_sys_stop_timer(&bta_dm_search_cb.rmt_name_timer);

    if ((p_msg = (tBTA_DM_REM_NAME *) GKI_getbuf(sizeof(tBTA_DM_REM_NAME))) != NULL)
    {
        bdcpy (p_msg->result.disc_res.bd_addr, bta_dm_search_cb.peer_bdaddr);
        strncpy((char*)p_msg->result.disc_res.bd_name, (char*)p_remote_name->remote_bd_name, BTA_DM_NAME_LEN);
        p_msg->hdr.event = BTA_DM_REMT_NAME_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_cancel_rmt_name
**
** Description      Cancels a remote name request that takes too long
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_cancel_rmt_name (tBTA_DM_MSG *p_data)
{
    BTM_CancelRemoteDeviceName();
}

/*******************************************************************************
**
** Function         bta_dm_authorize_cback
**
** Description      cback requesting authorization
**
**
** Returns          UINT8
**
*******************************************************************************/
static UINT8 bta_dm_authorize_cback (BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, UINT8 *service_name, UINT8 service_id, BOOLEAN is_originator)
{
    tBTA_DM_SEC sec_event;
    UINT8       index = 1;

    bdcpy(sec_event.authorize.bd_addr, bd_addr);
    strncpy((char*)sec_event.authorize.bd_name, (char*)bd_name, BTA_DM_NAME_LEN);

    while(index <= BTA_MAX_SERVICE_ID)
    {
        /* get the BTA service id corresponding to BTM id */
        if(bta_service_id_to_btm_srv_id_lkup_tbl[index] == service_id)
        {
            sec_event.authorize.service = index;
            break;
        }
        index++;
    }

    /* if supported service callback otherwise not authorized */
    if(bta_dm_cb.p_sec_cback && (index <= BTA_MAX_SERVICE_ID))
    {
        bta_dm_cb.p_sec_cback(BTA_DM_AUTHORIZE_EVT, &sec_event);
        return BTM_CMD_STARTED;
    }
    else
    {
        return BTM_NOT_AUTHORIZED;
    }
}

/*******************************************************************************
**
** Function         bta_dm_pinname_cback
**
** Description      Callback requesting pin_key
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_pinname_cback (tBTM_REMOTE_DEV_NAME *p_result)
{
    tBTA_DM_SEC sec_event;
    UINT32      length;

    /* Retrieved saved device class and bd_addr */
    bdcpy(sec_event.pin_req.bd_addr, bta_dm_cb.pin_bd_addr);
    BTA_COPY_DEVICE_CLASS(sec_event.pin_req.dev_class, bta_dm_cb.pin_dev_class);

    if (p_result && p_result->status == BTM_SUCCESS)
    {
        length = (p_result->length < BTA_DM_NAME_LEN) ? p_result->length : BTA_DM_NAME_LEN;
        memcpy(sec_event.pin_req.bd_name, p_result->remote_bd_name, length);
        sec_event.pin_req.bd_name[BTA_DM_NAME_LEN] = 0;
    }
    else    /* No name found */
        sec_event.pin_req.bd_name[0] = 0;

    bta_dm_cb.p_sec_cback(BTA_DM_PIN_REQ_EVT, &sec_event);
}

/*******************************************************************************
**
** Function         bta_dm_pin_cback
**
** Description      Callback requesting pin_key
**
**
** Returns          UINT8
**
*******************************************************************************/
static UINT8 bta_dm_pin_cback (BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name)
{
    tBTA_DM_SEC sec_event;

    if (!bta_dm_cb.p_sec_cback)
        return BTM_NOT_AUTHORIZED;

    /* If the device name is not known, save bdaddr and devclass and initiate a name request */
    if (bd_name[0] == 0)
    {
        bdcpy(bta_dm_cb.pin_bd_addr, bd_addr);
        BTA_COPY_DEVICE_CLASS(bta_dm_cb.pin_dev_class, dev_class);
        if ((BTM_ReadRemoteDeviceName(bd_addr, (tBTM_CMPL_CB *) bta_dm_pinname_cback)) == BTM_CMD_STARTED)
            return BTM_CMD_STARTED;

        APPL_TRACE_WARNING0(" bta_dm_pin_cback() -> Failed to start Remote Name Request  ");
    }

    bdcpy(sec_event.pin_req.bd_addr, bd_addr);
    BTA_COPY_DEVICE_CLASS(sec_event.pin_req.dev_class, dev_class);
    strncpy((char*)sec_event.pin_req.bd_name, (char*)bd_name, BTA_DM_NAME_LEN);
    sec_event.pin_req.bd_name[BTA_DM_NAME_LEN] = 0;

    bta_dm_cb.p_sec_cback(BTA_DM_PIN_REQ_EVT, &sec_event);
    return BTM_CMD_STARTED;
}

/*******************************************************************************
**
** Function         bta_dm_link_key_request_cback
**
** Description      Callback requesting the link key of a device. BTM keeps the
**                  keys, so there is none here
**
**
** Returns          UINT8
**
*******************************************************************************/
UINT8 bta_dm_link_key_request_cback (BD_ADDR bd_addr, LINK_KEY key)
{
    return BTM_NOT_AUTHORIZED;
}

/*******************************************************************************
**
** Function         bta_dm_new_link_key_cback
**
** Description      Callback from BTM to notify new link key
**
**
** Returns          UINT8
**
*******************************************************************************/
static UINT8 bta_dm_new_link_key_cback(BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, LINK_KEY key, UINT8 key_type)
{
    tBTA_DM_SEC sec_event;

    bdcpy(sec_event.auth_cmpl.bd_addr, bd_addr);
    memcpy(sec_event.auth_cmpl.bd_name, bd_name, (BTA_DM_NAME_LEN-1));
    sec_event.auth_cmpl.bd_name[BTA_DM_NAME_LEN-1] = 0;
    memcpy(sec_event.auth_cmpl.key, key, LINK_KEY_LEN);
    sec_event.auth_cmpl.key_present = TRUE;
    sec_event.auth_cmpl.success = TRUE;

    if(bta_dm_cb.p_sec_cback)
    {
        bta_dm_cb.p_sec_cback(BTA_DM_AUTH_CMPL_EVT, &sec_event);
    }

    return BTM_CMD_STARTED;
}

/*******************************************************************************
**
** Function         bta_dm_authentication_complete_cback
**
** Description      Authentication complete callback from BTM
**
**
** Returns          UINT8
**
*******************************************************************************/
static UINT8 bta_dm_authentication_complete_cback(BD_ADDR bd_addr, DEV_CLASS dev_class, tBTM_BD_NAME bd_name, int result)
{
    tBTA_DM_SEC sec_event;

    if(result != BTM_SUCCESS)
    {
        bdcpy(sec_event.auth_cmpl.bd_addr, bd_addr);
        memcpy(sec_event.auth_cmpl.bd_name, bd_name, (BTA_DM_NAME_LEN-1));
        sec_event.auth_cmpl.bd_name[BTA_DM_NAME_LEN-1] = 0;
        sec_event.auth_cmpl.success = FALSE;
        sec_event.auth_cmpl.key_present = FALSE;

        if(bta_dm_cb.p_sec_cback)
        {
            bta_dm_cb.p_sec_cback(BTA_DM_AUTH_CMPL_EVT, &sec_event);
        }
    }

    return BTM_SUCCESS;
}

/*******************************************************************************
**
** Function         bta_dm_local_addr_cback
**
** Description      Callback from BTM with the address of the local device
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_local_addr_cback(void *p_addr)
{
    if(bta_dm_cb.p_sec_cback)
    {
        bta_dm_cb.p_sec_cback(BTA_DM_ENABLE_EVT, (tBTA_DM_SEC *)p_addr);
    }
}

/*******************************************************************************
**
** Function         bta_dm_signal_strength
**
** Description      Reads or stops reading of link quality/rssi
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_signal_strength(tBTA_DM_MSG *p_data)
{
    if(p_data->sig_strength.start)
    {
        bta_dm_cb.signal_strength_mask = p_data->sig_strength.mask;
        bta_dm_cb.signal_strength_period = p_data->sig_strength.period;
        bta_dm_signal_strength_timer_cback(NULL);
    }
    else
    {
        bta_sys_stop_timer(&bta_dm_cb.signal_strength_timer);
    }
}

/*******************************************************************************
**
** Function         bta_dm_signal_strength_timer_cback
**
** Description      Callback for the timer started for signal strength
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_signal_strength_timer_cback (void *p_tle)
{
    UINT8 i;

    if(bta_dm_cb.signal_strength_mask & BTA_SIG_STRENGTH_RSSI_MASK)
    {
        /* for all devices read rssi */
        for(i=0; i<bta_dm_cb.device_list.count ; i++)
        {
            BTM_ReadRSSI (bta_dm_cb.device_list.peer_device[i].peer_bdaddr, (tBTM_CMPL_CB*)bta_dm_rssi_cback);
        }
    }

    if(bta_dm_cb.signal_strength_mask & BTA_SIG_STRENGTH_LINK_QUALITY_MASK)
    {
        /* for all devices read link quality */
        for(i=0; i<bta_dm_cb.device_list.count ; i++)
        {
            BTM_ReadLinkQuality (bta_dm_cb.device_list.peer_device[i].peer_bdaddr, (tBTM_CMPL_CB*)bta_dm_link_quality_cback);
        }
    }

    if(bta_dm_cb.signal_strength_period)
    {
        bta_dm_cb.signal_strength_timer.p_cback = (TIMER_CBACK*)&bta_dm_signal_strength_timer_cback;
        bta_sys_start_timer(&bta_dm_cb.signal_strength_timer, 0, (UINT32)(bta_dm_cb.signal_strength_period*1000));
    }
}

/*******************************************************************************
**
** Function         bta_dm_acl_change_cback
**
** Description      Callback from btm when acl connection goes up or down
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_acl_change_cback(BD_ADDR p_bda, DEV_CLASS p_dc, BD_NAME p_bdn, BD_FEATURES features, BOOLEAN is_new)
{
    tBTA_DM_ACL_CHANGE * p_msg;

    if ((p_msg = (tBTA_DM_ACL_CHANGE *) GKI_getbuf(sizeof(tBTA_DM_ACL_CHANGE))) != NULL)
    {
        bdcpy (p_msg->bd_addr, p_bda);
        p_msg->is_new = is_new;
        p_msg->hdr.event = BTA_DM_ACL_CHANGE_EVT;
        bta_sys_sendmsg(p_msg);
    }
}

/*******************************************************************************
**
** Function         bta_dm_acl_change
**
** Description      Process BTA_DM_ACL_CHANGE_EVT
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_acl_change(tBTA_DM_MSG *p_data)
{
    UINT8 i;
    UINT8 *p_bda = p_data->acl_change.bd_addr;
    tBTA_DM_SEC conn;

    if(p_data->acl_change.is_new)
    {
        for(i=0; i<bta_dm_cb.device_list.count; i++)
        {
            if(!bdcmp( bta_dm_cb.device_list.peer_device[i].peer_bdaddr, p_bda))
                break;
        }

        if(i == bta_dm_cb.device_list.count)
        {
            bdcpy(bta_dm_cb.device_list.peer_device[bta_dm_cb.device_list.count].peer_bdaddr, p_bda);
            bta_dm_cb.device_list.count++;
        }

        bta_dm_cb.device_list.peer_device[i].conn_state = BTA_DM_CONNECTED;
        bta_dm_cb.device_list.peer_device[i].pref_role = BTA_ANY_ROLE;

        bdcpy(conn.link_up.bd_addr, p_bda);
        bta_dm_cb.p_sec_cback(BTA_DM_LINK_UP_EVT, &conn);
    }
    else
    {
        for(i=0; i<bta_dm_cb.device_list.count; i++)
        {
            if(!bdcmp( bta_dm_cb.device_list.peer_device[i].peer_bdaddr, p_bda))
            {
                for(; i<bta_dm_cb.device_list.count ; i++)
                {
                    memcpy(&bta_dm_cb.device_list.peer_device[i], &bta_dm_cb.device_list.peer_device[i+1], sizeof(bta_dm_cb.device_list.peer_device[i]));
                }
                break;
            }
        }
        bta_dm_cb.device_list.count--;

        if(bta_dm_search_cb.wait_disc && !bdcmp(bta_dm_search_cb.peer_bdaddr, p_bda))
        {
            bta_dm_search_cb.wait_disc = FALSE;

            if(bta_dm_search_cb.sdp_results)
            {
                APPL_TRACE_EVENT0(" timer stopped  ");
                bta_sys_stop_timer(&bta_dm_search_cb.search_timer);
                bta_dm_discover_next_device();
            }
        }

        if(bta_dm_cb.disabling)
        {
            if(!BTM_GetNumAclLinks())
            {
                bta_dm_cb.disabling = FALSE;
                bta_sys_stop_timer(&bta_dm_cb.disable_timer);

                /* start a timer to make sure that the profiles get the disconnect event */
                bta_dm_cb.disable_timer.p_cback = (TIMER_CBACK*)&bta_dm_disable_conn_down_timer_cback;
                bta_sys_start_timer(&bta_dm_cb.disable_timer, 0, BTA_DM_DISABLE_CONN_DOWN_TIMER_MS);
            }
        }

        bdcpy(conn.link_down.bd_addr, p_bda);
        conn.link_down.status = (UINT8) btm_get_acl_disc_reason_code();
        bta_dm_cb.p_sec_cback(BTA_DM_LINK_DOWN_EVT, &conn);
    }
}

/*******************************************************************************
**
** Function         bta_dm_disable_conn_down_timer_cback
**
** Description      Sends disable event to application
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_disable_conn_down_timer_cback (void *p_tle)
{
    bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
}

/*******************************************************************************
**
** Function         bta_dm_rssi_cback
**
** Description      Callback from btm with the RSSI of a link
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_rssi_cback (tBTM_RSSI_RESULTS *p_result)
{
    tBTA_DM_SIG_STRENGTH sig_strength;

    if(p_result->status == BTM_SUCCESS)
    {
        bdcpy(sig_strength.bd_addr, p_result->rem_bda);
        sig_strength.mask = BTA_SIG_STRENGTH_RSSI_MASK;
        sig_strength.rssi_value = p_result->rssi;
        bta_dm_cb.p_sec_cback(BTA_DM_SIG_STRENGTH_EVT, (tBTA_DM_SEC *)&sig_strength);
    }
}

/*******************************************************************************
**
** Function         bta_dm_link_quality_cback
**
** Description      Callback from btm with the quality of a link
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_link_quality_cback (tBTM_LINK_QUALITY_RESULTS *p_result)
{
    tBTA_DM_SIG_STRENGTH sig_strength;

    if(p_result->status == BTM_SUCCESS)
    {
        bdcpy(sig_strength.bd_addr, p_result->rem_bda);
        sig_strength.mask = BTA_SIG_STRENGTH_LINK_QUALITY_MASK;
        sig_strength.link_quality_value = p_result->link_quality;
        bta_dm_cb.p_sec_cback(BTA_DM_SIG_STRENGTH_EVT, (tBTA_DM_SEC *)&sig_strength);
    }
}

/*******************************************************************************
**
** Function         bta_dm_l2cap_server_compress_cback
**
** Description      L2CAP asks for the memory of a compression engine
**
**
** Returns          BOOLEAN
**
*******************************************************************************/
static BOOLEAN bta_dm_l2cap_server_compress_cback(BD_ADDR bd_addr, UINT32 param2, UINT32 param3, UINT32 param4, UINT32 param5,
                                                  UINT32 param6, UINT32 param7, UINT8 **memory_p, UINT32 *memory_size)
{
    BOOLEAN result = FALSE;
    int     i;

    for(i=0; i<BTA_DM_NUM_COMPRESS_SRVCS; i++)
    {
        if((bta_dm_compress_srvcs[i].state == TRUE) && !bdcmp(bta_dm_compress_srvcs[i].peer_bdaddr, bd_addr))
        {
            APPL_TRACE_EVENT1("bta_dm_l2cap_server_compress_cback, BTA ID %d", bta_dm_compress_srvcs[i].id);
            result = bta_dm_co_get_compress_memory(bta_dm_compress_srvcs[i].id, memory_p, memory_size);
            break;
        }
    }

    return result;
}

/*******************************************************************************
**
** Function         bta_dm_compress_cback
**
** Description      Conn change callback from sys for data compression
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_compress_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr)
{
    UINT8   i, j, k;
    BOOLEAN blocked;

    if(status == BTA_SYS_CONN_OPEN)
    {
        for(i=1; i<=p_bta_dm_compress_cfg[0].app_id; i++)
        {
            if(((app_id == p_bta_dm_compress_cfg[i].app_id) || (p_bta_dm_compress_cfg[i].app_id == BTA_ALL_APP_ID))
                && (p_bta_dm_compress_cfg[i].id == id)
                && (p_bta_dm_compress_cfg[i].cfg == BTA_DM_COMPRESS_ALLOWED))
            {
                /* is a service connected that does not go along with compression? */
                blocked = FALSE;
                for(j=1; j<=p_bta_dm_compress_cfg[0].app_id; j++)
                {
                    if(p_bta_dm_compress_cfg[j].cfg == BTA_DM_COMPRESS_BLOCKED)
                    {
                        for(k=0; k<bta_dm_conn_srvcs.count; k++)
                        {
                            if(bta_dm_conn_srvcs.conn_srvc[k].id == p_bta_dm_compress_cfg[j].id)
                                blocked = TRUE;
                        }
                    }
                }

                if(!blocked)
                {
                    bta_dm_compress_srvcs[i-1].app_id = app_id;
                    bta_dm_compress_srvcs[i-1].id = id;
                    bdcpy(bta_dm_compress_srvcs[i-1].peer_bdaddr, peer_addr);
                    bta_dm_compress_srvcs[i-1].state = TRUE;
                    APPL_TRACE_EVENT3("bta_dm_compress_cback open app_id %d, BTA id %d, state %d",
                        bta_dm_compress_srvcs[i-1].app_id, bta_dm_compress_srvcs[i-1].id, bta_dm_compress_srvcs[i-1].state);
                }
                break;
            }
        }
    }
    else if(status == BTA_SYS_CONN_CLOSE)
    {
        for(i=1; i<=p_bta_dm_compress_cfg[0].app_id; i++)
        {
            if(((app_id == p_bta_dm_compress_cfg[i].app_id) || (p_bta_dm_compress_cfg[i].app_id == BTA_ALL_APP_ID))
                && (p_bta_dm_compress_cfg[i].id == id))
            {
                bta_dm_compress_srvcs[i-1].state = FALSE;
                APPL_TRACE_EVENT3("bta_dm_compress_cback close app_id %d, BTA id %d, state %d",
                    bta_dm_compress_srvcs[i-1].app_id, bta_dm_compress_srvcs[i-1].id, bta_dm_compress_srvcs[i-1].state);
                break;
            }
        }
    }
}

/*******************************************************************************
**
** Function         bta_dm_rm_cback
**
** Description      Role management callback from sys
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_rm_cback(tBTA_SYS_CONN_STATUS status, UINT8 id, UINT8 app_id, BD_ADDR peer_addr)
{
    UINT8 i, j;
    tBTA_PREF_ROLES role;

    if(status == BTA_SYS_CONN_OPEN)
    {
        for(i=0; i<bta_dm_cb.device_list.count; i++)
        {
            if(!bdcmp( bta_dm_cb.device_list.peer_device[i].peer_bdaddr, peer_addr))
            {
                bta_dm_cb.device_list.peer_device[i].conn_state = BTA_DM_CONNECTED;

                for(j=1; j<= p_bta_dm_rm_cfg[0].app_id; j++)
                {
                    if(((p_bta_dm_rm_cfg[j].app_id == app_id) || (p_bta_dm_rm_cfg[j].app_id == BTA_ALL_APP_ID))
                        && (p_bta_dm_rm_cfg[j].id == id))
                    {
                        role = p_bta_dm_rm_cfg[j].cfg;

                        if(role > bta_dm_cb.device_list.peer_device[i].pref_role )
                            bta_dm_cb.device_list.peer_device[i].pref_role = role;
                        break;
                    }
                }
                break;
            }
        }
    }
}

/*******************************************************************************
**
** Function         bta_dm_get_remname
**
** Description      Returns a pointer to the remote name stored in the DM control
**                  block if it exists, or from the BTM memory.
**
**
** Returns          char *
**
*******************************************************************************/
static char *bta_dm_get_remname(void)
{
    char *p_name = bta_dm_search_cb.peer_name;
    char *p_temp;

    /* If the name isn't already stored, try retrieving from BTM */
    if (*p_name == 0)
        if ((p_temp = BTM_SecReadDevName(bta_dm_search_cb.peer_bdaddr)) != NULL)
            p_name = p_temp;

    return p_name;
}

/*******************************************************************************
**
** Function         bta_dm_keep_acl
**
** Description      Chooses if the links stay up when BTA is disabled
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_keep_acl(tBTA_DM_MSG *p_data)
{
    bta_dm_cb.keep_acl = (BOOLEAN) p_data->hdr.layer_specific;

    if(bta_dm_cb.keep_acl)
    {
        L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 0xffff);
        L2CA_SetIdleTimeout(0, 0xffff, TRUE);
    }
    else
    {
        L2CA_SetIdleTimeoutByBdAddr((UINT8 *)BT_BD_ANY, 2);
        L2CA_SetIdleTimeout(0, 2, TRUE);
    }
}

/*******************************************************************************
**
** Function         bta_dm_immediate_disable
**
** Description      Sends the disable event to the application at once, because the
**                  controller does not answer any more
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_immediate_disable(void)
{
    bta_dm_cb.p_sec_cback(BTA_DM_DISABLE_EVT, NULL);
}

/*******************************************************************************
**
** Function         bta_dm_reset_complete
**
** Description      The controller has been reset
**
**
** Returns          void
**
*******************************************************************************/
static void bta_dm_reset_complete(void *param)
{
}

/*******************************************************************************
**
** Function         bta_dm_send_hci_reset
**
** Description      Resets the controller
**
**
** Returns          void
**
*******************************************************************************/
void bta_dm_send_hci_reset(tBTA_DM_MSG *p_data)
{
    BT_HDR *p;

    bta_sys_cb.hci_failed = TRUE;

    if((p = HCI_GET_CMD_BUF(HCIC_PARAM_SIZE_WRITE_PARAM1)) != NULL)
    {
        btsnd_hcic_write_scan_enable(p, HCI_NO_SCAN_ENABLED);
    }

    BTM_SendHciReset(bta_dm_reset_complete);
}

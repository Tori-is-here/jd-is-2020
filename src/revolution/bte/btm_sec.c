/******************************************************************************
 *
 *  Copyright (C) 1999-2012 Broadcom Corporation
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
 *  This file contains functions for the Bluetooth Security Manager
 *
 ******************************************************************************/

#include <cstring>
#include "bt_types.h"
#include "hcimsgs.h"
#include "btu.h"
#include "btm_int.h"
#include "l2c_int.h"

/* Time in seconds to wait for a PIN code and for the name of a device */
#define BTM_SEC_PIN_CODE_TIMEOUT        60
#define BTM_SEC_RMT_NAME_TIMEOUT        30

/* The security service record is not available */
#define BTM_NO_AVAIL_SEC_SERVICES       ((UINT16) 0xffff)

/********************************************************************************/
/*              L O C A L    F U N C T I O N     P R O T O T Y P E S            */
/********************************************************************************/
static tBTM_SEC_SERV_REC *btm_sec_find_first_serv (UINT16 psm);
static tBTM_SEC_SERV_REC *btm_sec_find_next_serv (tBTM_SEC_SERV_REC *p_cur);
static tBTM_SEC_SERV_REC *btm_sec_find_mx_serv (UINT8 is_originator, UINT16 psm,
                                                UINT32 mx_proto_id,
                                                UINT32 mx_chan_id);

static tBTM_STATUS btm_sec_execute_procedure (tBTM_SEC_DEV_REC *p_dev_rec);
static BOOLEAN  btm_sec_start_get_name (tBTM_SEC_DEV_REC *p_dev_rec);
static BOOLEAN  btm_sec_start_authentication (tBTM_SEC_DEV_REC *p_dev_rec);
static BOOLEAN  btm_sec_start_encryption (tBTM_SEC_DEV_REC *p_dev_rec);
static UINT8    btm_sec_start_authorization (tBTM_SEC_DEV_REC *p_dev_rec);
static BOOLEAN  btm_sec_are_all_trusted(UINT32 p_mask[]);
static void     btm_sec_collision_timeout (TIMER_LIST_ENT *p_tle);
static void     btm_sec_pin_code_request_timeout (TIMER_LIST_ENT *p_tle);
static void     btm_sec_clear_orig_service (tBTM_SEC_DEV_REC *p_dev_rec);
static void     btm_restore_mode(void);
static void     btm_restore_pin_type(void);


/*******************************************************************************
**
** Function         BTM_SecRegister
**
** Description      Application manager calls this function to register for
**                  security services.  There can be one and only one application
**                  saving link keys.  BTM allows only first registration.
**
** Returns          TRUE if registered OK, else FALSE
**
*******************************************************************************/
BOOLEAN  BTM_SecRegister (tBTM_APPL_INFO *p_cb_info)
{
    btm_cb.api = *p_cb_info;
    BTM_TRACE_EVENT0 ("BTM_Sec: application registered");
    return(TRUE);
}


/*******************************************************************************
**
** Function         BTM_SecAddRmtNameNotifyCallback
**
** Description      Any profile can register to be notified when name of the
**                  remote device is resolved.
**
** Returns          TRUE if registered OK, else FALSE
**
*******************************************************************************/
BOOLEAN  BTM_SecAddRmtNameNotifyCallback (tBTM_RMT_NAME_CALLBACK *p_callback)
{
    int i;

    for (i = 0; i < BTM_SEC_MAX_RMT_NAME_CALLBACKS; i++)
    {
        if (btm_cb.p_rmt_name_callback[i] == NULL)
        {
            btm_cb.p_rmt_name_callback[i] = p_callback;
            return(TRUE);
        }
    }

    return(FALSE);
}


/*******************************************************************************
**
** Function         BTM_SecDeleteRmtNameNotifyCallback
**
** Description      Any profile can deregister notification when a new Link Key
**                  is generated per connection.
**
** Returns          TRUE if OK, else FALSE
**
*******************************************************************************/
BOOLEAN  BTM_SecDeleteRmtNameNotifyCallback (tBTM_RMT_NAME_CALLBACK *p_callback)
{
    int i;

    for (i = 0; i < BTM_SEC_MAX_RMT_NAME_CALLBACKS; i++)
    {
        if (btm_cb.p_rmt_name_callback[i] == p_callback)
        {
            btm_cb.p_rmt_name_callback[i] = NULL;
            return(TRUE);
        }
    }

    return(FALSE);
}


/*******************************************************************************
**
** Function         BTM_SetSecurityMode
**
** Description      Set security mode for the device
**
** Returns          void
**
*******************************************************************************/
void BTM_SetSecurityMode (UINT8 security_mode)
{
    UINT8   old_mode = btm_cb.security_mode;

    BTM_TRACE_API1 ("BTM_SetSecurityMode: mode:%d", security_mode);

    btm_cb.security_mode = security_mode;

    if ((old_mode == BTM_SEC_MODE_LINK) && (security_mode != BTM_SEC_MODE_LINK))
    {
        /* Lower the security mode from link level to service level */
        BTM_TRACE_DEBUG0("BTM_SetSecurityMode: Authen Enable -> FALSE");
        btsnd_hcic_write_auth_enable (FALSE);
        btsnd_hcic_write_encr_mode (HCI_ENCRYPT_MODE_DISABLED);
    }
    if ((old_mode != BTM_SEC_MODE_LINK) && (security_mode == BTM_SEC_MODE_LINK))
    {
        /* Authentication and encryption are done for every connection */
        BTM_TRACE_DEBUG0("BTM_SetSecurityMode: Authen Enable -> TRUE");
        btsnd_hcic_write_auth_enable (TRUE);
        btsnd_hcic_write_encr_mode (HCI_ENCRYPT_MODE_POINT_TO_POINT);
    }
}

/*******************************************************************************
**
** Function         BTM_SetPinType
**
** Description      Set PIN type for the device.
**
** Returns          void
**
*******************************************************************************/
void BTM_SetPinType (UINT8 pin_type, PIN_CODE pin_code, UINT8 pin_code_len)
{
    BTM_TRACE_API3 ("BTM_SetPinType: pin type %d [variable-0, fixed-1], code %s, length %d",
                    pin_type, (char *) pin_code, pin_code_len);

    /* If device is not up security mode will be set as a part of startup */
    if (btm_cb.devcb.state > BTM_DEV_STATE_WAIT_AFTER_RESET)
        btsnd_hcic_write_pin_type (pin_type);

    btm_cb.cfg.pin_type     = pin_type;
    btm_cb.cfg.pin_code_len = pin_code_len;
    memcpy (btm_cb.cfg.pin_code, pin_code, pin_code_len);
}

#define BTM_NO_AVAIL_SEC_SERVICES   ((UINT16) 0xffff)

/*******************************************************************************
**
** Function         BTM_SetSecurityLevel
**
** Description      Register service security level with Security Manager
**
** Parameters:      is_originator - TRUE if originating the connection, FALSE if not
**                  p_name      - Name of the service relevant only if
**                                authorization will show this name to user. ignored
**                                if BTM_SEC_SERVICE_NAME_LEN is 0.
**                  service_id  - service ID for the service passed to authorization callback
**                  sec_level   - bit mask of the security features
**                  psm         - L2CAP PSM
**                  mx_proto_id - protocol ID of multiplexing proto below
**                  mx_chan_id  - channel ID of multiplexing proto below
**
** Returns          TRUE if registered OK, else FALSE
**
*******************************************************************************/
BOOLEAN BTM_SetSecurityLevel (BOOLEAN is_originator, char *p_name, UINT8 service_id,
                              UINT16 sec_level, UINT16 psm, UINT32 mx_proto_id,
                              UINT32 mx_chan_id)
{
    tBTM_SEC_SERV_REC   *p_srec;
    UINT16               index;
    UINT16               first_unused_record = BTM_NO_AVAIL_SEC_SERVICES;
    BOOLEAN              record_allocated = FALSE;

    /* See if the record can be reused (same service name, psm, mx_proto_id,
       service_id, and mx_chan_id), or obtain the next unused record */
    p_srec = &btm_cb.sec_serv_rec[0];

    for (index = 0; index < BTM_SEC_MAX_SERVICE_RECORDS; index++, p_srec++)
    {
        /* Check if there is already a record for this service */
        if (p_srec->security_flags & BTM_SEC_IN_USE)
        {
            if (p_srec->psm == psm                  &&
                p_srec->mx_proto_id == mx_proto_id  &&
                service_id == p_srec->service_id    &&
                (!strncmp (p_name, (char *) p_srec->orig_service_name,
                           BTM_SEC_SERVICE_NAME_LEN) ||
                 !strncmp (p_name, (char *) p_srec->term_service_name,
                           BTM_SEC_SERVICE_NAME_LEN)))
            {
                record_allocated = TRUE;
                break;
            }
        }
        /* Mark the first available service record */
        else if (!record_allocated)
        {
            record_allocated = TRUE;
            first_unused_record = index;
        }
    }

    if (record_allocated)
    {
        /* Process the request if service record is available */
        /* If a duplicate service wasn't found, use the first available */
        if (index >= BTM_SEC_MAX_SERVICE_RECORDS)
        {
            index = first_unused_record;
            p_srec = &btm_cb.sec_serv_rec[index];
        }

        p_srec->psm         = psm;
        p_srec->service_id  = service_id;
        p_srec->mx_proto_id = mx_proto_id;

        if (is_originator)
        {
            p_srec->orig_mx_chan_id = mx_chan_id;
            /* clear out the old setting, just in case it exists */
            p_srec->security_flags &= ~(BTM_SEC_OUT_AUTHORIZE | BTM_SEC_OUT_ENCRYPT | BTM_SEC_OUT_AUTHENTICATE);
            strncpy ((char *)p_srec->orig_service_name, p_name, BTM_SEC_SERVICE_NAME_LEN);
        }
        else
        {
            p_srec->term_mx_chan_id = mx_chan_id;
            /* clear out the old setting, just in case it exists */
            p_srec->security_flags &= ~(BTM_SEC_IN_AUTHORIZE | BTM_SEC_IN_ENCRYPT | BTM_SEC_IN_AUTHENTICATE);
            strncpy ((char *)p_srec->term_service_name, p_name, BTM_SEC_SERVICE_NAME_LEN);
        }

        p_srec->security_flags |= (sec_level | BTM_SEC_IN_USE);

        BTM_TRACE_API6("BTM_SEC_REG[%d]: id %d, is_orig %d, psm 0x%04x, proto_id %d, chan_id %d",
                       index, service_id, is_originator, psm, mx_proto_id, mx_chan_id);

        BTM_TRACE_API3("               : sec: 0x%x, service name [%s] (up to %d chars saved)",
                       p_srec->security_flags, p_name, BTM_SEC_SERVICE_NAME_LEN);
    }
    else
    {
        BTM_TRACE_WARNING1("BTM_SEC_REG: Out of Service Records (%d)",  BTM_SEC_MAX_SERVICE_RECORDS);
    }

    return(record_allocated);
}

/*******************************************************************************
**
** Function         BTM_PINCodeReply
**
** Description      This function is called after Security Manager submitted
**                  PIN code request to the UI.
**
** Parameters:      bd_addr      - Address of the device for which PIN was requested
**                  res          - result of the operation BTM_SUCCESS if success
**                  pin_len      - length in bytes of the PIN Code
**                  p_pin        - pointer to array with the PIN Code
**                  trusted_mask - bitwise OR of trusted services (array of UINT32)
**
*******************************************************************************/
void BTM_PINCodeReply (BD_ADDR bd_addr, UINT8 res, UINT8 pin_len, UINT8 *p_pin, UINT32 trusted_mask[])
{
    tBTM_SEC_DEV_REC *p_dev_rec;

    /* If timer already expired or has not been started ignore the reply */
    if (btm_cb.pin_code_tle.param)
    {
        btu_stop_timer (&btm_cb.pin_code_tle);
        btm_cb.pin_code_tle.param = 0;
        memset (btm_cb.pin_code_bda, 0xff, BD_ADDR_LEN);

        if (res != BTM_SUCCESS)
        {
            btm_cb.acl_disc_reason = HCI_ERR_HOST_REJECT_SECURITY;
            btsnd_hcic_pin_code_neg_reply (bd_addr);
        }
        else
        {
            btm_cb.acl_disc_reason = HCI_SUCCESS;
            btsnd_hcic_pin_code_req_reply (bd_addr, pin_len, p_pin);

            if ((p_dev_rec = btm_find_dev (bd_addr)) != NULL)
                BTM_SEC_COPY_TRUSTED_DEVICE(trusted_mask, p_dev_rec->trusted_mask);
        }
    }
}


/*******************************************************************************
**
** Function         BTM_DeviceAuthorized
**
** Description      This function is called after Security Manager submitted
**                  authorization request to the UI.
**
** Parameters:      bd_addr     - Address of the device for which PIN was requested
**                  res         - result of the operation BTM_SUCCESS if success
**
*******************************************************************************/
void BTM_DeviceAuthorized (BD_ADDR bd_addr, UINT8 res, UINT32 trusted_mask[])
{
    tBTM_SEC_DEV_REC *p_dev_rec;
    tBTM_STATUS       rc;

    if ((p_dev_rec = btm_find_dev (bd_addr)) == NULL)
    {
        BTM_TRACE_WARNING6 ("Security Manager: Attempting Authorization of Unknown Device Address [%02x%02x%02x%02x%02x%02x]",
                            bd_addr[0], bd_addr[1], bd_addr[2], bd_addr[3], bd_addr[4], bd_addr[5]);
        return;
    }

    BTM_TRACE_EVENT2 ("Security Manager: authorized status:%d State:%d",
                      res, (p_dev_rec) ? p_dev_rec->sec_state : 0);

    if (res == BTM_SUCCESS)
    {
        p_dev_rec->sec_flags |= BTM_SEC_AUTHORIZED;
        BTM_SEC_COPY_TRUSTED_DEVICE(trusted_mask, p_dev_rec->trusted_mask);
    }

    if (p_dev_rec->sec_state != BTM_SEC_STATE_AUTHORIZING)
        return;

    p_dev_rec->sec_state = BTM_SEC_STATE_IDLE;

    if (res != BTM_SUCCESS)
    {
        if (p_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);
            (*p_dev_rec->p_callback) (bd_addr, p_dev_rec->p_ref_data, res);
            p_dev_rec->p_callback = NULL;
        }
        return;
    }

    if ((rc = btm_sec_execute_procedure (p_dev_rec)) != BTM_CMD_STARTED)
    {
        if (p_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);
            (*p_dev_rec->p_callback) (bd_addr, p_dev_rec->p_ref_data, rc);
            p_dev_rec->p_callback = NULL;
        }
    }
}



/*******************************************************************************
**
** Function         BTM_SecBond
**
** Description      This function is called to perform bonding with peer device.
**                  If the connection is already up, but not secure, pairing
**                  is attempted.  If already paired BTM_SUCCESS is returned.
**
** Parameters:      bd_addr      - Address of the device to bond
**                  pin_len      - length in bytes of the PIN Code
**                  p_pin        - pointer to array with the PIN Code
**                  trusted_mask - bitwise OR of trusted services (array of UINT32)
**
**  Note: After 2.1 parameters are not used and preserved here not to change API
*******************************************************************************/
tBTM_STATUS BTM_SecBond (BD_ADDR bd_addr, UINT8 pin_len, UINT8 *p_pin, UINT32 trusted_mask[])
{
    tBTM_SEC_DEV_REC *p_dev_rec;
    tBTM_INQ_INFO    *p_inq_info;
    BOOLEAN           cmd_ok;
    UINT8             allow_switch;

    BTM_TRACE_API6 ("BTM_SecBond BDA: %02x:%02x:%02x:%02x:%02x:%02x",
                    bd_addr[0], bd_addr[1], bd_addr[2], bd_addr[3], bd_addr[4], bd_addr[5]);

    if (pin_len > PIN_CODE_LEN)
    {
        BTM_TRACE_ERROR1 ("BTM_SecBond: Illegal Pin len:%d", pin_len);
        return(BTM_ILLEGAL_VALUE);
    }

    if ((p_dev_rec = btm_find_dev (bd_addr)) == NULL)
    {
        if ((p_dev_rec = btm_sec_alloc_dev (bd_addr)) == NULL)
        {
            BTM_TRACE_ERROR0 ("BTM_SecBond: no device block");
            return(BTM_NO_RESOURCES);
        }
    }

    /* Finished if connection is active and already paired */
    if ( (p_dev_rec->hci_handle != BTM_SEC_INVALID_HANDLE)
         &&  (p_dev_rec->sec_flags & BTM_SEC_AUTHENTICATED) )
    {
        BTM_TRACE_WARNING0("BTM_SecBond -> Already Paired");
        return(BTM_SUCCESS);
    }

    /* Tell controller to get rid of the link key if it has one stored */
    if ((BTM_DeleteStoredLinkKey (bd_addr, NULL)) != BTM_SUCCESS)
        return(BTM_NO_RESOURCES);

    p_dev_rec->security_required = BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE;
    p_dev_rec->is_originator     = TRUE;
    BTM_SEC_COPY_TRUSTED_DEVICE(trusted_mask, p_dev_rec->trusted_mask);

    /* Save the PIN code */
    btm_cb.pin_code_len = pin_len;
    if (pin_len)
        memcpy (btm_cb.pin_code, p_pin, pin_len);

    p_dev_rec->sec_flags &= ~(BTM_SEC_LINK_KEY_KNOWN | BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED);

    /* The special case when we authenticate keyboard.  Set pin type to fixed */
    /* It would be probably better to do it from the application, but it is  */
    /* complicated */
    if (((p_dev_rec->dev_class[1] & BTM_COD_MAJOR_CLASS_MASK) == BTM_COD_MAJOR_PERIPHERAL)
        && (p_dev_rec->dev_class[2] & BTM_COD_MINOR_KEYBOARD)
        && (btm_cb.cfg.pin_type != HCI_PIN_TYPE_FIXED))
    {
        btm_cb.pin_type_changed = TRUE;
        btsnd_hcic_write_pin_type (HCI_PIN_TYPE_FIXED);
    }

    btm_cb.disc_reason = 0;

    /* If connection already exists... */
    if (p_dev_rec->hci_handle != BTM_SEC_INVALID_HANDLE)
    {
        p_dev_rec->sec_flags &= ~BTM_SEC_LINK_KEY_KNOWN;

        if (!btm_sec_start_authentication (p_dev_rec))
            return(BTM_NO_RESOURCES);

        /* Mark lcb as not created for bonding */
        btm_cb.bond_created_conn = FALSE;
        return(BTM_CMD_STARTED);
    }

    /* If we are not in security mode 3 the controller has to authenticate this connection */
    if (btm_cb.security_mode != BTM_SEC_MODE_LINK)
    {
        BTM_TRACE_DEBUG0("BTM_SecBond: Authen Enable -> TRUE");
        if (!btsnd_hcic_write_auth_enable (TRUE))
        {
            BTM_TRACE_ERROR0 ("BTM_SecBond: no buffer");
            return(BTM_NO_RESOURCES);
        }
        btm_cb.security_mode_changed = TRUE;
    }

    btm_cb.bond_created_conn = TRUE;

    /* If local device supports switch, allow it when the connection is created */
    allow_switch = HCI_SWITCH_SUPPORTED(BTM_ReadLocalFeatures()) ? HCI_CR_CONN_ALLOW_SWITCH
                                                                 : HCI_CR_CONN_NOT_ALLOW_SWITCH;
    p_dev_rec->was_known = FALSE;

    if ((p_inq_info = BTM_InqDbRead (bd_addr)) != NULL)
    {
        cmd_ok = btsnd_hcic_create_conn (bd_addr,
                                         HCI_PKT_TYPES_MASK_DM1 | HCI_PKT_TYPES_MASK_DH1,
                                         p_inq_info->results.page_scan_rep_mode,
                                         p_inq_info->results.page_scan_mode,
                                         (UINT16)(p_inq_info->results.clock_offset | BTM_CLOCK_OFFSET_VALID),
                                         allow_switch);
    }
    else
    {
        cmd_ok = btsnd_hcic_create_conn (bd_addr,
                                         HCI_PKT_TYPES_MASK_DM1 | HCI_PKT_TYPES_MASK_DH1,
                                         HCI_PAGE_SCAN_REP_MODE_R1,
                                         HCI_MANDATARY_PAGE_SCAN_MODE,
                                         p_dev_rec->clock_offset,
                                         allow_switch);
    }

    if (cmd_ok)
        return(BTM_CMD_STARTED);

    BTM_TRACE_ERROR0 ("BTM_SecBond: no buffer");
    btm_restore_mode();
    return(BTM_NO_RESOURCES);
}


/*******************************************************************************
**
** Function         BTM_SetEncryption
**
** Description      This function is called to ensure that connection is
**                  encrypted.  Should be called only on an open connection.
**                  Typically only needed for connections that first want to
**                  bring up unencrypted links, then later encrypt them.
**
** Parameters:      bd_addr       - Address of the peer device
**                  p_callback    - Pointer to callback function called if
**                                  this function returns PENDING after required
**                                  procedures are completed.  Can be set to NULL
**                                  if status is not desired.
**                  p_ref_data    - pointer to any data the caller wishes to receive
**                                  in the callback function upon completion.
*                                   can be set to NULL if not used.
**
** Returns          BTM_SUCCESS   - already encrypted
**                  BTM_PENDING   - command will be returned in the callback
**                  BTM_WRONG_MODE- connection not up.
**                  BTM_BUSY      - security procedures are currently active
**                  BTM_MODE_UNSUPPORTED - if security manager not linked in.
**
*******************************************************************************/
tBTM_STATUS BTM_SetEncryption (BD_ADDR bd_addr, tBTM_SEC_CBACK *p_callback,
                               void *p_ref_data)
{
    tBTM_SEC_DEV_REC  *p_dev_rec;
    tBTM_STATUS       rc;


    p_dev_rec = btm_find_dev (bd_addr);
    if (!p_dev_rec || (p_dev_rec->hci_handle == BTM_SEC_INVALID_HANDLE))
    {
        /* Connection should be up and runnning */
        BTM_TRACE_WARNING0 ("Security Manager: BTM_SetEncryption not connected");

        if (p_callback)
            (*p_callback) (bd_addr, p_ref_data, BTM_WRONG_MODE);

        return(BTM_WRONG_MODE);
    }


    if (
       (p_dev_rec->sec_flags & (BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED))
       == (BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED))
    {
        BTM_TRACE_EVENT0 ("Security Manager: BTM_SetEncryption already encrypted");

        if (p_callback)
            (*p_callback) (bd_addr, p_ref_data, BTM_SUCCESS);

        return(BTM_SUCCESS);
    }

    if (p_dev_rec->p_callback)
    {
        /* Connection should be up and runnning */
        BTM_TRACE_WARNING0 ("Security Manager: BTM_SetEncryption busy");

        if (p_callback)
            (*p_callback) (bd_addr, p_ref_data, BTM_BUSY);

        return(BTM_BUSY);
    }

    p_dev_rec->p_callback        = p_callback;
    p_dev_rec->p_ref_data        = p_ref_data;
    p_dev_rec->security_required |= (BTM_SEC_IN_AUTHENTICATE | BTM_SEC_IN_ENCRYPT);
    p_dev_rec->is_originator     = FALSE;

    BTM_TRACE_API4 ("Security Manager: BTM_SetEncryption Handle:%d State:%d Flags:0x%x Required:0x%x",
                    p_dev_rec->hci_handle, p_dev_rec->sec_state, p_dev_rec->sec_flags,
                    p_dev_rec->security_required);

        rc = btm_sec_execute_procedure (p_dev_rec);

    if ( rc != BTM_CMD_STARTED)
    {
        if (p_callback)
        {
            p_dev_rec->p_callback = NULL;
            (*p_callback) (bd_addr, p_dev_rec->p_ref_data, rc);
        }
    }
    return(rc);
}

/*******************************************************************************
**
** Function         BTM_PasskeyReqReply
**
** Description      This function is called to provide the passkey for
**                  Simple Pairing in response to BTM_SP_KEY_REQ_EVT
**
** Parameters:      res     - result of the operation BTM_SUCCESS if success
**                  bd_addr - Address of the peer device
**                  passkey - numeric value in the range of
**                  BTM_MIN_PASSKEY_VAL(0) - BTM_MAX_PASSKEY_VAL(999999(0xF423F)).
**
*******************************************************************************/
#if (BTM_LOCAL_IO_CAPS != BTM_IO_CAP_NONE)
#endif

/*******************************************************************************
**
** Function         BTM_SendKeypressNotif
**
** Description      This function is used during the passkey entry model
**                  by a device with KeyboardOnly IO capabilities
**                  (very likely to be a HID Device).
**                  It is called by a HID Device to inform the remote device when
**                  a key has been entered or erased.
**
** Parameters:      bd_addr - Address of the peer device
**                  type - notification type
**
*******************************************************************************/
#if (BTM_LOCAL_IO_CAPS != BTM_IO_CAP_NONE)
#endif


/************************************************************************
**              I N T E R N A L     F U N C T I O N S
*************************************************************************/
/*******************************************************************************
**
** Function         btm_sec_l2cap_access_req
**
** Description      This function is called by the L2CAP to grant permission to
**                  establish L2CAP connection to or from the peer device.
**
** Parameters:      bd_addr       - Address of the peer device
**                  psm           - L2CAP PSM
**                  is_originator - TRUE if protocol above L2CAP originates
**                                  connection
**                  p_callback    - Pointer to callback function called if
**                                  this function returns PENDING after required
**                                  procedures are complete. MUST NOT BE NULL.
**
** Returns          tBTM_STATUS
**
*******************************************************************************/
#define BTM_SEC_OUT_FLAGS   (BTM_SEC_OUT_AUTHENTICATE | BTM_SEC_OUT_ENCRYPT | BTM_SEC_OUT_AUTHORIZE)
#define BTM_SEC_IN_FLAGS    (BTM_SEC_IN_AUTHENTICATE | BTM_SEC_IN_ENCRYPT | BTM_SEC_IN_AUTHORIZE)

tBTM_STATUS btm_sec_l2cap_access_req (BD_ADDR bd_addr, UINT16 psm, UINT16 handle,
                                      BOOLEAN is_originator,
                                      tBTM_SEC_CALLBACK *p_callback)
{
    tBTM_SEC_DEV_REC  *p_dev_rec;
    tBTM_SEC_SERV_REC *p_serv_rec;
    UINT8              security_required;
    tBTM_STATUS        rc;

    /* Find or get oldest record */
    if ((p_dev_rec = btm_find_dev (bd_addr)) == NULL)
    {
        if ((p_dev_rec = btm_sec_alloc_dev (bd_addr)) == NULL)
        {
            BTM_TRACE_WARNING1 ("Security Manager: l2cap_access_req PSM:%d no resources", psm);
            if (p_callback)
                (*p_callback) (bd_addr, NULL, BTM_NO_RESOURCES);
            return(BTM_NO_RESOURCES);
        }
    }

    p_dev_rec->hci_handle = handle;

    /* Find the service record for the PSM */
    p_serv_rec = btm_sec_find_first_serv (psm);

    /* If there is no application registered with this PSM do not allow connection */
    if (!p_serv_rec)
    {
        BTM_TRACE_WARNING1 ("Security Manager: l2cap_access_req PSM:%d no application registerd", psm);
        if (p_callback)
            (*p_callback) (bd_addr, NULL, BTM_MODE_UNSUPPORTED);
        return(BTM_MODE_UNSUPPORTED);
    }

    /* Keep the record that was selected when the outgoing connection was requested */
    if (!is_originator || (is_originator && p_dev_rec->p_cur_service == NULL))
        p_dev_rec->p_cur_service = p_serv_rec;

    security_required = p_serv_rec->security_flags;

    /* If there are multiple service records used through the same PSM */
    /* leave security decision for the multiplexor on the top */
    if ((btm_sec_find_next_serv (p_serv_rec)) != NULL)
    {
        BTM_TRACE_EVENT1 ("Security Manager: l2cap_access_req PSM:%d postponed for multiplexer", psm);
        if (p_callback)
            (*p_callback) (bd_addr, NULL, BTM_SUCCESS);
        return(BTM_SUCCESS);
    }

    p_dev_rec->p_callback        = p_callback;
    p_dev_rec->p_ref_data        = NULL;
    p_dev_rec->security_required = security_required;
    p_dev_rec->is_originator     = is_originator;

    BTM_TRACE_EVENT5 ("Security Manager: l2cap_access_req PSM:%d Handle:%d State:%d Flags:0x%x Required:0x%x",
                      psm, handle, p_dev_rec->sec_state, p_dev_rec->sec_flags, security_required);

    /* Incoming connections have to be authorized each time */
    if (!is_originator && (security_required & BTM_SEC_IN_AUTHORIZE))
    {
        p_dev_rec->sec_flags &= ~BTM_SEC_AUTHORIZED;

        BTM_TRACE_EVENT3 ("Security Manager: trusted:0x%04x%04x Flags:0x%x",
                          p_dev_rec->trusted_mask[1], p_dev_rec->trusted_mask[0], p_dev_rec->sec_flags);
    }

    if ((rc = btm_sec_execute_procedure (p_dev_rec)) != BTM_CMD_STARTED)
    {
        if (p_callback)
        {
            (*p_callback) (bd_addr, p_dev_rec->p_ref_data, rc);
            p_dev_rec->p_callback = NULL;
        }
    }

    return(rc);
}

/*******************************************************************************
**
** Function         btm_sec_mx_access_request
**
** Description      This function is called by all Multiplexing Protocols during
**                  establishing connection to or from peer device to grant
**                  permission to establish application connection.
**
** Parameters:      bd_addr       - Address of the peer device
**                  psm           - L2CAP PSM
**                  is_originator - TRUE if protocol above L2CAP originates
**                                  connection
**                  mx_proto_id   - protocol ID of the multiplexer
**                  mx_chan_id    - multiplexer channel to reach application
**                  p_callback    - Pointer to callback function called if
**                                  this function returns PENDING after required
**                                  procedures are completed
**                  p_ref_data    - Pointer to any reference data needed by the
**                                  the callback function.
**
** Returns          BTM_CMD_STARTED
**
*******************************************************************************/
void btm_sec_mx_access_request (BD_ADDR bd_addr, UINT16 psm, BOOLEAN is_originator,
                                UINT32 mx_proto_id, UINT32 mx_chan_id,
                                tBTM_SEC_CALLBACK *p_callback, void *p_ref_data)
{
    tBTM_SEC_DEV_REC  *p_dev_rec;
    tBTM_SEC_SERV_REC *p_serv_rec;
    tBTM_STATUS        rc;

    /* Find or get oldest record */
    if ((p_dev_rec = btm_find_dev (bd_addr)) == NULL)
    {
        if ((p_dev_rec = btm_sec_alloc_dev (bd_addr)) == NULL)
        {
            if (p_callback)
                (*p_callback) (bd_addr, p_ref_data, BTM_NO_RESOURCES);
            return;
        }
    }

    /* Find the service record for the PSM */
    p_serv_rec = btm_sec_find_mx_serv (is_originator, psm, mx_proto_id, mx_chan_id);

    /* If there is no application registered with this PSM do not allow connection */
    if (!p_serv_rec)
    {
        if (p_callback)
            (*p_callback) (bd_addr, p_ref_data, BTM_MODE_UNSUPPORTED);

        BTM_TRACE_ERROR3 ("Security Manager: MX service not found PSM:%d Proto:%d SCN:%d",
                          psm, mx_proto_id, mx_chan_id);
        return;
    }

    p_dev_rec->p_cur_service     = p_serv_rec;
    p_dev_rec->security_required = p_serv_rec->security_flags;
    p_dev_rec->is_originator     = is_originator;
    p_dev_rec->p_callback        = p_callback;
    p_dev_rec->p_ref_data        = p_ref_data;

    /* Although authentication and encryption are per-link requirements, authorization is per */
    /* access request, so force the authorization check again */
    p_dev_rec->sec_flags &= ~BTM_SEC_AUTHORIZED;

    if ((rc = btm_sec_execute_procedure (p_dev_rec)) != BTM_CMD_STARTED)
    {
        if (p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);
            (*p_callback) (bd_addr, p_ref_data, (UINT8)rc);
            p_dev_rec->p_callback = NULL;
        }
    }
}

/*******************************************************************************
**
** Function         btm_sec_conn_req
**
** Description      This function is when the peer device is requesting
**                  connection
**
** Returns          void
**
*******************************************************************************/
void btm_sec_conn_req (UINT8 *bda, UINT8 *dc)
{
    tBTM_SEC_DEV_REC  *p_dev_rec;
    BT_HDR            *p;

    /* If the application wants to be connected to paired devices only, reject any other device */
    if (btm_cb.connect_only_paired)
    {
        p_dev_rec = btm_find_dev (bda);
        if (!p_dev_rec || !(p_dev_rec->sec_flags & BTM_SEC_LINK_KEY_KNOWN))
        {
            BTM_TRACE_EVENT0 ("Security Manager: connect request from not paired device");
            if ((p = HCI_GET_CMD_BUF(HCIC_PARAM_SIZE_REJECT_CONN)) != NULL)
                btsnd_hcic_reject_conn (p, bda, HCI_ERR_HOST_REJECT_DEVICE);
            return;
        }
    }

    /* Ask the application if it wants this connection */
    if (btm_cb.p_conn_filter_cb)
    {
        if (!(* btm_cb.p_conn_filter_cb) (bda, dc))
        {
            if ((p = HCI_GET_CMD_BUF(HCIC_PARAM_SIZE_REJECT_CONN)) != NULL)
                btsnd_hcic_reject_conn (p, bda, HCI_ERR_HOST_REJECT_DEVICE);
            return;
        }
    }

    /* Host is not interested or approved connection.  Save BDA and DC and */
    /* pass request to L2CAP */
    memcpy (btm_cb.connecting_bda, bda, BD_ADDR_LEN);
    memcpy (btm_cb.connecting_dc,  dc,  DEV_CLASS_LEN);

    l2c_link_hci_conn_req (bda);
}

/*******************************************************************************
**
** Function         btm_sec_init
**
** Description      This function is on the SEC startup
**
** Returns          void
**
*******************************************************************************/
void btm_sec_init (UINT8 sec_mode)
{
    btm_cb.security_mode = sec_mode;
    memset (btm_cb.pin_code_bda, 0xff, BD_ADDR_LEN);
}

/*******************************************************************************
**
** Function         btm_sec_dev_reset
**
** Description      This function should be called after device reset
**
** Returns          void
**
*******************************************************************************/
void btm_sec_dev_reset (void)
{
    if (btm_cb.security_mode == BTM_SEC_MODE_LINK)
    {
        btsnd_hcic_write_auth_enable (TRUE);
        btsnd_hcic_write_encr_mode (HCI_ENCRYPT_MODE_POINT_TO_POINT);
    }
}

/*******************************************************************************
**
** Function         btm_sec_abort_access_req
**
** Description      This function is called by the L2CAP or RFCOMM to abort
**                  the pending operation.
**
** Parameters:      bd_addr       - Address of the peer device
**
** Returns          void
**
*******************************************************************************/
void btm_sec_abort_access_req (BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev (bd_addr);

    if (!p_dev_rec)
        return;

    if (btm_cb.api.p_abort_callback)
        (*btm_cb.api.p_abort_callback)(bd_addr, p_dev_rec->dev_class, p_dev_rec->sec_bd_name);

    if ((p_dev_rec->sec_state != BTM_SEC_STATE_AUTHORIZING)
        && (p_dev_rec->sec_state != BTM_SEC_STATE_AUTHENTICATING))
        return;

    p_dev_rec->sec_state  = BTM_SEC_STATE_IDLE;
    btm_sec_clear_orig_service (p_dev_rec);
    p_dev_rec->p_callback = NULL;
}

/*******************************************************************************
**
** Function         btm_sec_rmt_name_request_complete
**
** Description      This function is called when remote name was obtained from
**                  the peer device
**
** Returns          void
**
*******************************************************************************/
void btm_sec_rmt_name_request_complete (UINT8 *p_bd_addr, UINT8 *p_bd_name, UINT8 status)
{
    tBTM_SEC_DEV_REC *p_dev_rec;
    UINT8            result;
    int              i;

    /* If remote name request failed, p_bd_addr is null and we need to search */
    /* based on state assuming that we are doing 1 at a time */
    if (p_bd_addr)
        p_dev_rec = btm_find_dev (p_bd_addr);
    else
    {
        p_dev_rec = &btm_cb.sec_dev_rec[0];

        for (i = 0; i < BTM_SEC_MAX_DEVICE_RECORDS; i++, p_dev_rec++)
        {
            if ((p_dev_rec->sec_flags & BTM_SEC_IN_USE)
                && (p_dev_rec->sec_state == BTM_SEC_STATE_GETTING_NAME))
                break;
        }

        if (i == BTM_SEC_MAX_DEVICE_RECORDS)
            p_dev_rec = NULL;
    }

    BTM_TRACE_EVENT2 ("Security Manager: rmt_name_complete status:%d State:%d",
                      status, (p_dev_rec) ? p_dev_rec->sec_state : 0);

    if (!p_dev_rec)
        return;

    if (status == HCI_SUCCESS)
    {
        memcpy (p_dev_rec->sec_bd_name, p_bd_name, BTM_MAX_REM_BD_NAME_LEN);
        p_dev_rec->sec_flags |= BTM_SEC_NAME_KNOWN;

        /* Notify all clients waiting for name to be resolved */
        for (i = 0; i < BTM_SEC_MAX_RMT_NAME_CALLBACKS; i++)
        {
            if (btm_cb.p_rmt_name_callback[i])
                (*btm_cb.p_rmt_name_callback[i])(p_bd_addr, p_dev_rec->dev_class,
                                                 p_dev_rec->sec_bd_name);
        }
    }

    /* If we were delaying asking UI for a link key notification because name was not resolved, do it now */
    if (p_dev_rec->link_key_not_sent)
    {
        /* If bonding a new device the notification is sent when the connection is complete */
        if ((p_dev_rec->security_required & BTM_SEC_BOND) && !p_dev_rec->was_known)
            return;

        p_dev_rec->link_key_not_sent = FALSE;

        if (btm_cb.api.p_link_key_callback)
            (*btm_cb.api.p_link_key_callback) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                               p_dev_rec->sec_bd_name,
                                               p_dev_rec->link_key, p_dev_rec->link_key_type);

        for (i = 0; i < BTM_SEC_MAX_LINK_KEY_CALLBACKS; i++)
        {
            if (btm_cb.p_link_key_callback[i])
                (*btm_cb.p_link_key_callback[i]) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                                  p_dev_rec->sec_bd_name,
                                                  p_dev_rec->link_key, p_dev_rec->link_key_type);
        }
    }

    /* If this is a bonding procedure can disconnect the link now */
    if ((p_dev_rec->security_required & BTM_SEC_BOND)
        && (p_dev_rec->sec_flags & BTM_SEC_AUTHENTICATED))
    {
        p_dev_rec->security_required &= ~(BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE);

        btsnd_hcic_disconnect (p_dev_rec->hci_handle, HCI_ERR_PEER_USER);
        return;
    }

    if (p_dev_rec->sec_state != BTM_SEC_STATE_GETTING_NAME)
        return;

    p_dev_rec->sec_state = BTM_SEC_STATE_IDLE;

    /* If get name failed, notify the waiting layer */
    if (status != HCI_SUCCESS)
    {
        if (p_dev_rec->p_callback)
        {
            (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, BTM_ERR_PROCESSING);
            p_dev_rec->p_callback = NULL;
        }
        return;
    }

    /* Remote Name succeeded, execute the next security procedure, if any */
    result = (UINT8)btm_sec_execute_procedure (p_dev_rec);

    /* If result is pending reply from the user or from the device is pending */
    if (result == BTM_CMD_STARTED)
        return;

    /* There is no next procedure or start of procedure failed, notify the waiting layer */
    if (p_dev_rec->p_callback)
    {
        (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, result);
        p_dev_rec->p_callback = NULL;
    }
}

/*******************************************************************************
**
** Function         btm_sec_auth_complete
**
** Description      This function is when authentication of the connection is
**                  completed by the LM
**
** Returns          void
**
*******************************************************************************/
void btm_sec_auth_complete (UINT16 handle, UINT8 status)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);
    tBTM_STATUS        rc;

    BTM_TRACE_EVENT2 ("Security Manager: auth_complete status:%d State:%d",
                      status, (p_dev_rec) ? p_dev_rec->sec_state : 0);

    /* For transaction collision we need to wait and repeat.  There is no need */
    /* for random timeout because only slave should receive the result */
    btm_restore_mode();
    btm_restore_pin_type();

    /* If the bonding used an existing connection, a disconnection may have been postponed */
    if (p_dev_rec && (p_dev_rec->security_required & BTM_SEC_BOND) && !btm_cb.bond_created_conn)
    {
        p_dev_rec->security_required &= ~(BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE);

        if (btm_cb.disc_reason)
            btm_sec_disconnect (handle, btm_cb.disc_reason);
    }

    if (!p_dev_rec)
        return;

    if (p_dev_rec->sec_state != BTM_SEC_STATE_AUTHENTICATING)
    {
        if (btm_cb.api.p_auth_complete_callback && (status != HCI_SUCCESS))
            (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr,
                                                    p_dev_rec->dev_class,
                                                    p_dev_rec->sec_bd_name, status);
        return;
    }

    /* There can be a race condition, when we are starting authentication and
    ** the peer device is doing encryption.
    ** If first we receive encryption change up, then initiated authentication
    ** can not be performed.  According to the spec we can not do authentication
    ** on the encrypted link, so device is correct.
    */
    if ((status == HCI_ERR_COMMAND_DISALLOWED)
        && ((p_dev_rec->sec_flags & (BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED)) ==
            (BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED)))
    {
        status = HCI_SUCCESS;
    }

    /* Currently we do not notify user if it is a keyboard which connects */
    /* User probably Disabled the keyboard while it was asleap.  Let her try */
    if (btm_cb.api.p_auth_complete_callback)
        (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr,
                                                p_dev_rec->dev_class,
                                                p_dev_rec->sec_bd_name, status);

    p_dev_rec->sec_state = BTM_SEC_STATE_IDLE;

    /* If this is a bonding procedure can disconnect the link now */
    if (p_dev_rec->security_required & BTM_SEC_BOND)
    {
        p_dev_rec->security_required &= ~(BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE);

        btsnd_hcic_disconnect (p_dev_rec->hci_handle, HCI_ERR_PEER_USER);
        return;
    }

    /* If authentication failed, notify the waiting layer */
    if (status != HCI_SUCCESS)
    {
        if (p_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);
            (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, BTM_ERR_PROCESSING);
            p_dev_rec->p_callback = NULL;
        }

        btsnd_hcic_disconnect (p_dev_rec->hci_handle, HCI_ERR_AUTH_FAILURE);
        return;
    }

    p_dev_rec->sec_flags |= BTM_SEC_AUTHENTICATED;

    /* Authentication succeeded, execute the next security procedure, if any */
    if ((rc = btm_sec_execute_procedure (p_dev_rec)) != BTM_CMD_STARTED)
    {
        /* There is no next procedure, or procedure failed to start, notify the caller */
        if (p_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);
            (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, rc);
            p_dev_rec->p_callback = NULL;
        }
    }
}

/*******************************************************************************
**
** Function         btm_sec_mkey_comp_event
**
** Description      This function is when encryption of the connection is
**                  completed by the LM
**
** Returns          void
**
*******************************************************************************/
void btm_sec_mkey_comp_event (UINT16 handle, UINT8 status, UINT8 key_flg)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);
    UINT8 bd_addr[BD_ADDR_LEN] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff} ;

    BTM_TRACE_EVENT2 ("Security Manager: mkey comp status:%d State:%d",
                      status, (p_dev_rec) ? p_dev_rec->sec_state : 0);

    /* If encryption setup failed, notify the waiting layer */
    /* There is no next procedure or start of procedure failed, notify the waiting layer */
    if (btm_cb.mkey_cback)
    {
        if (!p_dev_rec)
            (btm_cb.mkey_cback)(bd_addr, status, key_flg );
        else
            (btm_cb.mkey_cback)(p_dev_rec->bd_addr, status, key_flg );
    }
}

/*******************************************************************************
**
** Function         btm_sec_encrypt_change
**
** Description      This function is when encryption of the connection is
**                  completed by the LM
**
** Returns          void
**
*******************************************************************************/
void btm_sec_encrypt_change (UINT16 handle, UINT8 status, UINT8 encr_enable)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);
    UINT8              result;

    BTM_TRACE_EVENT2 ("Security Manager: encrypt_change status:%d State:%d",
                      status, (p_dev_rec) ? p_dev_rec->sec_state : 0);

    if (!p_dev_rec)
        return;

    /* For transaction collision we need to wait and repeat.  There is no need */
    /* for random timeout because only slave should receive the result */
    if (status == HCI_ERR_LMP_ERR_TRANS_COLLISION)
    {
        btm_cb.p_collided_dev_rec = p_dev_rec;
        btm_cb.sec_collision_tle.param = (UINT32) btm_sec_collision_timeout;
        btu_start_timer (&btm_cb.sec_collision_tle, BTU_TTYPE_USER_FUNC, 1);
        return;
    }

    /* If encryption setup failed, notify the waiting layer */
    if (status != HCI_SUCCESS)
    {
        if (p_dev_rec->p_callback)
        {
            (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, BTM_ERR_PROCESSING);
            p_dev_rec->p_callback = NULL;
        }
        return;
    }

    p_dev_rec->sec_flags |= BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED;

    if (p_dev_rec->sec_state != BTM_SEC_STATE_ENCRYPTING)
        return;

    p_dev_rec->sec_state = BTM_SEC_STATE_IDLE;

    /* Encryption setup succeeded, execute the next security procedure, if any */
    result = (UINT8)btm_sec_execute_procedure (p_dev_rec);

    /* If result is pending reply from the user or from the device is pending */
    if (result == BTM_CMD_STARTED)
        return;

    /* There is no next procedure or start of procedure failed, notify the waiting layer */
    if (p_dev_rec->p_callback)
    {
        (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, result);
        p_dev_rec->p_callback = NULL;
    }
}

/*******************************************************************************
**
** Function         btm_sec_is_bonding
**
** Description      This function checks if a connection is used for bonding
**
** Returns          TRUE if a bonding procedure is running on the connection
**
*******************************************************************************/
BOOLEAN btm_sec_is_bonding (UINT16 handle)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);

    if (p_dev_rec && (p_dev_rec->security_required & BTM_SEC_BOND))
        return(TRUE);

    return(FALSE);
}

/*******************************************************************************
**
** Function         btm_sec_connected
**
** Description      This function is when a connection to the peer device is
**                  establsihed
**
** Returns          void
**
*******************************************************************************/
void btm_sec_connected (UINT8 *bda, UINT16 handle, UINT8 status, UINT8 enc_mode)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev (bda);
    tBTM_STATUS        rc;
    int                i;

    BTM_TRACE_EVENT3 ("Security Manager: btm_sec_connected handle:%d status:%d enc_mode:%d",
                      handle, status, enc_mode);

    if (!p_dev_rec)
    {
        /* There is no device record for new connection.  Allocate one */
        if (status == HCI_SUCCESS)
        {
            p_dev_rec = btm_sec_alloc_dev (bda);
            if (!p_dev_rec)
                return;
        }
        else
        {
            /* can not find the device record and the status is error,
             * just ignore it */
            return;
        }
    }
    else    /* Update the timestamp for this device */
    {
        p_dev_rec->timestamp = btm_cb.dev_rec_count++;
        p_dev_rec->was_known = TRUE;
    }

    if (p_dev_rec->security_required & BTM_SEC_BOND)
    {
        /* The controller settings were changed for the bonding only */
        btm_restore_mode();
        btm_restore_pin_type();
    }

    /* If connection was made to do bonding restore link security if changed */
    if (status != HCI_SUCCESS)
    {
        /* If connection failed because of the pairing or authentication, remove the link key */
        if ((status == HCI_ERR_AUTH_FAILURE)
            || (status == HCI_ERR_KEY_MISSING)
            || (status == HCI_ERR_HOST_REJECT_SECURITY)
            || (status == HCI_ERR_PAIRING_NOT_ALLOWED)
            || (status == HCI_ERR_UNIT_KEY_USED)
            || (status == HCI_ERR_PAIRING_WITH_UNIT_KEY_NOT_SUPPORTED)
            || (status == HCI_ERR_ENCRY_MODE_NOT_ACCEPTABLE)
            || (status == HCI_ERR_REPEATED_ATTEMPTS)
            || (status == HCI_ERR_LMP_RESPONSE_TIMEOUT)
            || (p_dev_rec->security_required & BTM_SEC_BOND))
        {
            p_dev_rec->security_required &= ~(BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE);
            p_dev_rec->sec_flags &= ~BTM_SEC_LINK_KEY_KNOWN;

            /* If the PIN code was never entered, report that the pairing was rejected */
            if (btm_cb.pin_code_tle.param)
            {
                btu_stop_timer (&btm_cb.pin_code_tle);
                btm_cb.pin_code_tle.param = 0;
                status = HCI_ERR_HOST_REJECT_SECURITY;
            }

            if (btm_cb.acl_disc_reason == HCI_ERR_HOST_REJECT_SECURITY)
                status = HCI_ERR_HOST_REJECT_SECURITY;

            if (btm_cb.api.p_auth_complete_callback)
                (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr,
                                                        p_dev_rec->dev_class,
                                                        p_dev_rec->sec_bd_name, status);
        }
        /* p_auth_complete_callback might have freed the p_dev_rec, ensure it exists before accessing */
        else if (p_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (p_dev_rec);

            if ((status == HCI_ERR_CONNECTION_TOUT)
                || (status == HCI_ERR_UNSPECIFIED)
                || (status == HCI_ERR_PAGE_TIMEOUT))
                (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, BTM_DEVICE_TIMEOUT);
            else
                (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, BTM_ERR_PROCESSING);
        }
        return;
    }

    /* If the connection was created for bonding and the link key is waiting, bonding is done */
    if ((p_dev_rec->security_required & BTM_SEC_BOND) && p_dev_rec->link_key_not_sent)
    {
        p_dev_rec->link_key_not_sent = FALSE;

        if (btm_cb.api.p_link_key_callback)
            (*btm_cb.api.p_link_key_callback) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                               p_dev_rec->sec_bd_name,
                                               p_dev_rec->link_key, p_dev_rec->link_key_type);

        for (i = 0; i < BTM_SEC_MAX_LINK_KEY_CALLBACKS; i++)
        {
            if (btm_cb.p_link_key_callback[i])
                (*btm_cb.p_link_key_callback[i]) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                                  p_dev_rec->sec_bd_name,
                                                  p_dev_rec->link_key, p_dev_rec->link_key_type);
        }

        if (btm_cb.api.p_auth_complete_callback)
            (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr,
                                                    p_dev_rec->dev_class,
                                                    p_dev_rec->sec_bd_name, HCI_SUCCESS);

        p_dev_rec->security_required &= ~(BTM_SEC_BOND | BTM_SEC_OUT_AUTHENTICATE);

        btsnd_hcic_disconnect (handle, HCI_ERR_PEER_USER);
        return;
    }

    p_dev_rec->hci_handle = handle;

    /* role may not be correct here, it will be updated by l2cap, but we need to */
    /* notify btm_acl that link is up, so starting of rmt name request will not */
    /* set paging flag up */
    p_dev_rec->sec_flags &= ~(BTM_SEC_AUTHORIZED | BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED);

    if (enc_mode != HCI_ENCRYPT_MODE_DISABLED)
        p_dev_rec->sec_flags |= BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED;

    if (btm_cb.security_mode == BTM_SEC_MODE_LINK)
        p_dev_rec->sec_flags |= BTM_SEC_AUTHENTICATED;

    p_dev_rec->link_key_changed = FALSE;

    /* After connection is established we perform security if we do not know */
    /* the name, or if we are originator because some procedure can have */
    /* been scheduled while connection was down */
    if (!(p_dev_rec->sec_flags & BTM_SEC_NAME_KNOWN) || p_dev_rec->is_originator)
    {
        if ((rc = btm_sec_execute_procedure (p_dev_rec)) != BTM_CMD_STARTED)
        {
            if (p_dev_rec->p_callback)
            {
                btm_sec_clear_orig_service (p_dev_rec);
                (*p_dev_rec->p_callback) (p_dev_rec->bd_addr, p_dev_rec->p_ref_data, rc);
                p_dev_rec->p_callback = NULL;
            }
        }
    }
}

/*******************************************************************************
**
** Function         btm_sec_disconnect
**
** Description      This function is called to disconnect HCI link
**
** Returns          btm status
**
*******************************************************************************/
tBTM_STATUS btm_sec_disconnect (UINT16 handle, UINT8 reason)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);
    UINT8              old_state;

    if (!p_dev_rec)
        return(BTM_ILLEGAL_VALUE);

    /* If we are in the process of bonding we need to tell client that auth failed */
    if (p_dev_rec->security_required & BTM_SEC_BOND)
    {
        /* we are currently doing bonding.  Link will be disconnected when done */
        btm_cb.disc_reason = reason;
        return(BTM_SUCCESS);
    }

    old_state = p_dev_rec->sec_state;

    if (old_state == BTM_SEC_STATE_DISCONNECTING)
        return(BTM_CMD_STARTED);

    p_dev_rec->sec_state = BTM_SEC_STATE_DISCONNECTING;

    if (btsnd_hcic_disconnect (handle, reason))
        return(BTM_CMD_STARTED);

    p_dev_rec->sec_state = old_state;
    return(BTM_NO_RESOURCES);
}

/*******************************************************************************
**
** Function         btm_sec_disconnected
**
** Description      This function is when a connection to the peer device is
**                  dropped
**
** Returns          void
**
*******************************************************************************/
void btm_sec_disconnected (UINT16 handle, UINT8 reason)
{
    tBTM_SEC_DEV_REC  *p_dev_rec = btm_find_dev_by_handle (handle);

    if (!p_dev_rec)
        return;

    /* If we are in the process of bonding we need to tell client that auth failed */
    if ((p_dev_rec->security_required & BTM_SEC_BOND) && btm_cb.api.p_auth_complete_callback)
    {
        if (reason == HCI_ERR_REPEATED_ATTEMPTS)
            (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                                    p_dev_rec->sec_bd_name, HCI_ERR_REPEATED_ATTEMPTS);
        else
            (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                                    p_dev_rec->sec_bd_name, HCI_ERR_AUTH_FAILURE);
    }

    /* If the device is still waiting for the PIN code the pairing is over */
    if (btm_cb.pin_code_tle.param
        && (memcmp (btm_cb.pin_code_bda, p_dev_rec->bd_addr, BD_ADDR_LEN) == 0))
    {
        btu_stop_timer (&btm_cb.pin_code_tle);
        btm_cb.pin_code_tle.param = 0;
        memset (btm_cb.pin_code_bda, 0xff, BD_ADDR_LEN);

        if (btm_cb.api.p_auth_complete_callback)
            (*btm_cb.api.p_auth_complete_callback) (p_dev_rec->bd_addr, p_dev_rec->dev_class,
                                                    p_dev_rec->sec_bd_name, HCI_ERR_HOST_REJECT_SECURITY);
    }

    p_dev_rec->hci_handle = BTM_SEC_INVALID_HANDLE;
    p_dev_rec->sec_state  = BTM_SEC_STATE_IDLE;

    p_dev_rec->sec_flags &= ~(BTM_SEC_AUTHORIZED | BTM_SEC_AUTHENTICATED | BTM_SEC_ENCRYPTED);

    /* Remove temporary key and requirements */
    p_dev_rec->security_required &= BTM_SEC_IN_USE;
    p_dev_rec->p_callback = NULL;
}

/*******************************************************************************
**
** Function         btm_sec_link_key_notification
**
** Description      This function is called when a new connection link key is
**                  generated
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
void btm_sec_link_key_notification (UINT8 *p_bda, UINT8 *p_link_key, UINT8 key_type)
{
    tBTM_SEC_DEV_REC *p_dev_rec;
    int               i;

    if ((p_dev_rec = btm_find_dev (p_bda)) == NULL)
    {
        if ((p_dev_rec = btm_sec_alloc_dev (p_bda)) == NULL)
            return;
    }

    BTM_TRACE_EVENT6 ("btm_sec_link_key_notification()  BDA: %02x:%02x:%02x:%02x:%02x:%02x",
                      p_bda[0], p_bda[1], p_bda[2], p_bda[3], p_bda[4], p_bda[5]);
    BTM_TRACE_EVENT1 ("                                TYPE: %d", key_type);

    /* The key type was added to the event by version 1.1 of the specification */
    if (btm_cb.devcb.local_version.hci_version < HCI_PROTO_VERSION)
        p_dev_rec->link_key_type = BTM_LKEY_TYPE_IGNORE;
    else
        p_dev_rec->link_key_type = key_type;

    p_dev_rec->sec_flags |= BTM_SEC_LINK_KEY_KNOWN;
    memcpy (p_dev_rec->link_key, p_link_key, LINK_KEY_LEN);

    /* If name is not known at this point delay calling callback until the name is */
    /* resolved.  The same is done while a new device is being bonded */
    if (!(p_dev_rec->sec_flags & BTM_SEC_NAME_KNOWN)
        || ((p_dev_rec->security_required & BTM_SEC_BOND) && !p_dev_rec->was_known))
    {
        p_dev_rec->link_key_not_sent = TRUE;
        return;
    }

    if (btm_cb.api.p_link_key_callback)
        (*btm_cb.api.p_link_key_callback) (p_bda, p_dev_rec->dev_class,
                                           p_dev_rec->sec_bd_name,
                                           p_link_key, p_dev_rec->link_key_type);

    for (i = 0; i < BTM_SEC_MAX_LINK_KEY_CALLBACKS; i++)
    {
        if (btm_cb.p_link_key_callback[i])
            (*btm_cb.p_link_key_callback[i]) (p_bda, p_dev_rec->dev_class,
                                              p_dev_rec->sec_bd_name,
                                              p_link_key, p_dev_rec->link_key_type);
    }
}

/*******************************************************************************
**
** Function         btm_sec_link_key_request
**
** Description      This function is called when controller requests link key
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
void btm_sec_link_key_request (UINT8 *p_bda)
{
    tBTM_SEC_DEV_REC *p_dev_rec = btm_find_dev (p_bda);
    LINK_KEY          link_key;

    BTM_TRACE_EVENT6 ("btm_sec_link_key_request()  BDA: %02x:%02x:%02x:%02x:%02x:%02x",
                      p_bda[0], p_bda[1], p_bda[2], p_bda[3], p_bda[4], p_bda[5]);

    if (p_dev_rec && (p_dev_rec->sec_flags & BTM_SEC_LINK_KEY_KNOWN))
    {
        btsnd_hcic_link_key_req_reply (p_bda, p_dev_rec->link_key);
        return;
    }

    if (!p_dev_rec)
        p_dev_rec = btm_sec_alloc_dev (p_bda);

    /* Notify L2CAP to increase timeout */
    /* The link key is not in the database and it is not known to the manager */
    if (!(p_dev_rec->security_required & BTM_SEC_BOND) && btm_cb.api.p_link_key_req_callback)
    {
        if (p_dev_rec)
        {
            if ((*btm_cb.api.p_link_key_req_callback)(p_bda, p_dev_rec->link_key) == BTM_SUCCESS)
            {
                btsnd_hcic_link_key_req_reply (p_bda, p_dev_rec->link_key);
                return;
            }
        }
        else
        {
            if ((*btm_cb.api.p_link_key_req_callback)(p_bda, link_key) == BTM_SUCCESS)
            {
                btsnd_hcic_link_key_req_reply (p_bda, link_key);
                return;
            }
        }
    }

    /* The link key is not in the database and it is not known to the manager */
    btsnd_hcic_link_key_neg_reply (p_bda);
}

/*******************************************************************************
**
** Function         btm_sec_pin_code_request_timeout
**
** Description      This function is called when the application did not provide
**                  a PIN code in time
**
** Returns          void
**
*******************************************************************************/
static void btm_sec_pin_code_request_timeout (TIMER_LIST_ENT *p_tle)
{
    tBTM_CB *p_cb = &btm_cb;

    BTM_TRACE_EVENT0 ("btm_sec_pin_code_request_timeout()");

    p_cb->pin_code_tle.param = 0;
    memset (btm_cb.pin_code_bda, 0xff, BD_ADDR_LEN);
    btsnd_hcic_pin_code_neg_reply (p_cb->connecting_bda);
}


/******************************************************************
** S T A T I C     F U N C T I O N S
*******************************************************************/

/*******************************************************************************
**
** Function         btm_sec_pin_code_request
**
** Description      This function is called when controller requests PIN code
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
void btm_sec_pin_code_request (UINT8 *p_bda)
{
    tBTM_SEC_DEV_REC *p_dev_rec;
    tBTM_CB          *p_cb = &btm_cb;
    BOOLEAN           reject = FALSE;
    int               i = 0;

    BTM_TRACE_EVENT6 ("btm_sec_pin_code_request()  BDA: %02x:%02x:%02x:%02x:%02x:%02x",
                      p_bda[0], p_bda[1], p_bda[2], p_bda[3], p_bda[4], p_bda[5]);

    /* If pin type is fixed send the PIN right away */
    if (!p_cb->pairing_disabled && (p_cb->cfg.pin_type == HCI_PIN_TYPE_FIXED))
    {
        /* Do not accept a new device if there is no room for it */
        if (btm_find_dev (p_bda) == NULL)
        {
            for (p_dev_rec = &btm_cb.sec_dev_rec[0]; i < BTM_SEC_MAX_DEVICE_RECORDS; i++, p_dev_rec++)
            {
                if (!(p_dev_rec->sec_flags & BTM_SEC_IN_USE))
                    break;
            }
        }

        if (i >= BTM_SEC_MAX_DEVICE_RECORDS)
            btsnd_hcic_pin_code_neg_reply (p_bda);
        else
            btsnd_hcic_pin_code_req_reply (p_bda, p_cb->cfg.pin_code_len, p_cb->cfg.pin_code);
        return;
    }

    if ((p_dev_rec = btm_find_dev (p_bda)) == NULL)
        p_dev_rec = btm_sec_alloc_dev (p_bda);

    memcpy (btm_cb.pin_code_bda, p_bda, BD_ADDR_LEN);

    if (p_dev_rec)
    {
        /* Use the connecting device's CoD for the connection */
        if (!memcmp (p_bda, p_cb->connecting_bda, BD_ADDR_LEN))
            memcpy (p_dev_rec->dev_class, p_cb->connecting_dc, DEV_CLASS_LEN);

        /* We could have started connection after asking user for the PIN code */
        if (p_dev_rec->security_required & BTM_SEC_BOND)
        {
            BTM_TRACE_EVENT0 ("btm_sec_pin_code_request bonding sending reply");
            btsnd_hcic_pin_code_req_reply (p_bda, p_cb->pin_code_len, p_cb->pin_code);

            if (btm_cb.security_mode_changed)
            {
                btm_cb.security_mode_changed = FALSE;
                BTM_TRACE_DEBUG1 ("btm_sec_pin_code_request: Authen Enable -> %d", (btm_cb.security_mode == BTM_SEC_MODE_LINK));
                btsnd_hcic_write_auth_enable ((UINT8)(btm_cb.security_mode == BTM_SEC_MODE_LINK));
            }
        }
        /* If pairing disabled OR (no PIN callback and not bonding) */
        /* OR we could not allocate entry in the database reject pairing request */
        /* If the device is a keyboard that is connecting to us, the PIN has to be entered there */
        else if (p_cb->pairing_disabled
                 || !p_cb->api.p_pin_callback
                 || (!p_dev_rec->is_originator
                     && ((p_dev_rec->dev_class[1] & BTM_COD_MAJOR_CLASS_MASK) == BTM_COD_MAJOR_PERIPHERAL)
                     && (p_dev_rec->dev_class[2] & BTM_COD_MINOR_KEYBOARD)))
        {
            reject = TRUE;
        }
        /* Notify upper layer of PIN request and start expiration timer */
        else
        {
            memcpy (p_cb->connecting_bda, p_bda, BD_ADDR_LEN);
            memcpy (p_cb->connecting_dc,  p_dev_rec->dev_class, DEV_CLASS_LEN);

            p_cb->pin_code_tle.param = (UINT32) btm_sec_pin_code_request_timeout;
            btu_start_timer (&p_cb->pin_code_tle, BTU_TTYPE_USER_FUNC, BTM_SEC_PIN_CODE_TIMEOUT);

            (*p_cb->api.p_pin_callback) (p_bda, p_dev_rec->dev_class, p_dev_rec->sec_bd_name);
        }
    }
    else
        reject = TRUE;

    if (reject)
    {
        BTM_TRACE_WARNING3 ("btm_sec_pin_code_request(): Pairing disabled:%d; PIN callback:%x, Dev Rec:%x!",
                            p_cb->pairing_disabled, p_cb->api.p_pin_callback, p_dev_rec);
        btsnd_hcic_pin_code_neg_reply (p_bda);
    }
}


/*******************************************************************************
**
** Function         btm_sec_start_get_name
**
** Description      This function is called to start get name procedure
**
** Returns          TRUE if started
**
*******************************************************************************/
static BOOLEAN btm_sec_start_get_name (tBTM_SEC_DEV_REC *p_dev_rec)
{
    UINT8 tempstate = p_dev_rec->sec_state;

    p_dev_rec->sec_state = BTM_SEC_STATE_GETTING_NAME;

    if ((btm_initiate_rem_name (p_dev_rec->bd_addr, NULL, BTM_RMT_NAME_SEC,
                                BTM_SEC_RMT_NAME_TIMEOUT, NULL)) != BTM_CMD_STARTED)
    {
        p_dev_rec->sec_state = tempstate;
        return(FALSE);
    }

    return(TRUE);
}

/*******************************************************************************
**
** Function         btm_sec_start_authentication
**
** Description      This function is called to start authentication
**
** Returns          TRUE if started
**
*******************************************************************************/
static BOOLEAN btm_sec_start_authentication (tBTM_SEC_DEV_REC *p_dev_rec)
{
    p_dev_rec->sec_state = BTM_SEC_STATE_AUTHENTICATING;

    return(btsnd_hcic_auth_request (p_dev_rec->hci_handle));
}

/*******************************************************************************
**
** Function         btm_sec_start_encryption
**
** Description      This function is called to start encryption
**
** Returns          TRUE if started
**
*******************************************************************************/
static BOOLEAN btm_sec_start_encryption (tBTM_SEC_DEV_REC *p_dev_rec)
{
    if (!btsnd_hcic_set_conn_encrypt (p_dev_rec->hci_handle, TRUE))
        return(FALSE);

    p_dev_rec->sec_state = BTM_SEC_STATE_ENCRYPTING;
    return(TRUE);
}


/*******************************************************************************
**
** Function         btm_sec_update_clock_offset
**
** Description      This function is called to update clock offset
**
** Returns          void
**
*******************************************************************************/
void btm_sec_update_clock_offset (UINT16 handle, UINT16 clock_offset)
{
    tBTM_SEC_DEV_REC  *p_dev_rec;
    tBTM_INQ_INFO     *p_inq_info;

    if ((p_dev_rec = btm_find_dev_by_handle (handle)) == NULL)
        return;

    p_dev_rec->clock_offset = clock_offset | BTM_CLOCK_OFFSET_VALID;

    if ((p_inq_info = BTM_InqDbRead(p_dev_rec->bd_addr)) == NULL)
        return;

    p_inq_info->results.clock_offset = clock_offset | BTM_CLOCK_OFFSET_VALID;
}

/*******************************************************************************
**
** Function         btm_sec_are_all_trusted
**
** Description      This function is called check if all services are trusted
**
** Returns          TRUE if all are trusted, otherwise FALSE
**
*******************************************************************************/
static BOOLEAN btm_sec_are_all_trusted(UINT32 p_mask[])
{
    int trusted_inx;
    for (trusted_inx = 0; trusted_inx < BTM_SEC_SERVICE_ARRAY_SIZE; trusted_inx++)
    {
        if (p_mask[trusted_inx] != BTM_SEC_TRUST_ALL)
            return(FALSE);
    }

    return(TRUE);
}

/*******************************************************************************
**
** Function         btm_sec_find_first_serv
**
** Description      Look for the first record in the service database
**                  with specified PSM
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
static tBTM_SEC_SERV_REC *btm_sec_find_first_serv (UINT16 psm)
{
    tBTM_SEC_SERV_REC *p_serv_rec = &btm_cb.sec_serv_rec[0];
    int i;

    for (i = 0; i < BTM_SEC_MAX_SERVICE_RECORDS; i++, p_serv_rec++)
    {
        if ( (p_serv_rec->security_flags & BTM_SEC_IN_USE) && (p_serv_rec->psm == psm) )
            return(p_serv_rec);
    }
    return(NULL);
}


/*******************************************************************************
**
** Function         btm_sec_find_next_serv
**
** Description      Look for the next record in the service database
**                  with specified PSM
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
static tBTM_SEC_SERV_REC *btm_sec_find_next_serv (tBTM_SEC_SERV_REC *p_cur)
{
    tBTM_SEC_SERV_REC *p_serv_rec   = &btm_cb.sec_serv_rec[0];
    BOOLEAN            is_found = FALSE;
    int                i;

    for (i = 0; i < BTM_SEC_MAX_SERVICE_RECORDS; i++, p_serv_rec++)
    {
        if ((p_serv_rec->security_flags & BTM_SEC_IN_USE)
            && (p_serv_rec->psm == p_cur->psm) )
        {
            if (!is_found)
            {
                if (p_cur == p_serv_rec)
                    is_found = TRUE;
            }
            else
                return(p_serv_rec);
        }
    }
    return(NULL);
}


/*******************************************************************************
**
** Function         btm_sec_find_mx_serv
**
** Description      Look for the record in the service database with specified
**                  PSM and multiplexor channel information
**
** Returns          Pointer to the record or NULL
**
*******************************************************************************/
static tBTM_SEC_SERV_REC *btm_sec_find_mx_serv (UINT8 is_originator, UINT16 psm,
                                                UINT32 mx_proto_id, UINT32 mx_chan_id)
{
    tBTM_SEC_SERV_REC *p_serv_rec = &btm_cb.sec_serv_rec[0];
    int i;

    for (i = 0; i < BTM_SEC_MAX_SERVICE_RECORDS; i++, p_serv_rec++)
    {
        if ((p_serv_rec->security_flags & BTM_SEC_IN_USE)
            && (p_serv_rec->psm == psm)
            && (p_serv_rec->mx_proto_id == mx_proto_id)
            && (( is_originator && (p_serv_rec->orig_mx_chan_id  == mx_chan_id))
                || (!is_originator && (p_serv_rec->term_mx_chan_id  == mx_chan_id))))
        {
            return(p_serv_rec);
        }
    }
    return(NULL);
}


/*******************************************************************************
**
** Function         btm_sec_execute_procedure
**
** Description      This function is called to start required security
**                  procedure.  There is a case when multiplexing protocol
**                  calls this function on the originating side, connection to
**                  the peer will not be established.  This function in this
**                  case performs only authorization.
**
** Returns          BTM_SUCCESS     - permission is granted
**                  BTM_CMD_STARTED - in process
**                  BTM_NO_RESOURCES  - permission declined
**
*******************************************************************************/
static tBTM_STATUS btm_sec_execute_procedure (tBTM_SEC_DEV_REC *p_dev_rec)
{
    tL2C_LCB  *p_lcb;

    BTM_TRACE_EVENT3 ("btm_sec_execute_procedure: Required:0x%x Flags:0x%x State:%d",
                      p_dev_rec->security_required, p_dev_rec->sec_flags, p_dev_rec->sec_state);

    /* There is a chance that we are getting name.  Wait until done. */
    if (p_dev_rec->sec_state != 0)
        return(BTM_CMD_STARTED);

    /* If there is no connection yet, create it first */
    if (p_dev_rec->hci_handle == BTM_SEC_INVALID_HANDLE)
    {
        if ((p_lcb = l2cu_allocate_lcb (p_dev_rec->bd_addr)) == NULL)
        {
            L2CAP_TRACE_WARNING0 ("L2CAP - no LCB for L2CA_conn_req");
            return(BTM_NO_RESOURCES);
        }

        if (!l2cu_create_conn (p_lcb))
            return(BTM_NO_RESOURCES);

        p_dev_rec->is_originator = TRUE;
        return(BTM_CMD_STARTED);
    }

    /* If any security is required, get the name first */
    if (!(p_dev_rec->sec_flags & BTM_SEC_NAME_KNOWN)
        && (p_dev_rec->hci_handle != BTM_SEC_INVALID_HANDLE))
    {
        BTM_TRACE_EVENT0 ("Security Manager: Start get name");
        if (btm_sec_start_get_name (p_dev_rec))
            return(BTM_CMD_STARTED);

        p_dev_rec->sec_flags |= BTM_SEC_NAME_KNOWN;
    }

    /* If connection is not authenticated and authentication is required */
    /* start authentication and return PENDING to the caller */
    if (!(p_dev_rec->sec_flags & BTM_SEC_AUTHENTICATED)
        && (( p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_OUT_AUTHENTICATE))
            || (!p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_IN_AUTHENTICATE)))
        && (p_dev_rec->hci_handle != BTM_SEC_INVALID_HANDLE))
    {
        BTM_TRACE_EVENT0 ("Security Manager: Start authentication");

        if (!btm_sec_start_authentication (p_dev_rec))
            return(BTM_NO_RESOURCES);

        return(BTM_CMD_STARTED);
    }

    /* If connection is not encrypted and encryption is required */
    /* start encryption and return PENDING to the caller */
    if (!(p_dev_rec->sec_flags & BTM_SEC_ENCRYPTED)
        && (( p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_OUT_ENCRYPT))
            || (!p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_IN_ENCRYPT)))
        && (p_dev_rec->hci_handle != BTM_SEC_INVALID_HANDLE))
    {
        BTM_TRACE_EVENT0 ("Security Manager: Start encryption");

        if (!btm_sec_start_encryption (p_dev_rec))
            return(BTM_NO_RESOURCES);

        return(BTM_CMD_STARTED);
    }

    /* If connection is not authorized and authorization is required */
    /* start authorization and return PENDING to the caller */
    if (!(p_dev_rec->sec_flags & BTM_SEC_AUTHORIZED)
        && (( p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_OUT_AUTHORIZE))
            || (!p_dev_rec->is_originator && (p_dev_rec->security_required & BTM_SEC_IN_AUTHORIZE))))
    {
        if ((btm_sec_are_all_trusted(p_dev_rec->trusted_mask) == FALSE) &&
            (p_dev_rec->p_cur_service->service_id < BTM_SEC_MAX_SERVICES) &&
            (BTM_SEC_IS_SERVICE_TRUSTED(p_dev_rec->trusted_mask,
                                        p_dev_rec->p_cur_service->service_id) == FALSE))
        {
            BTM_TRACE_EVENT0 ("Security Manager: Start authorization");
            return(btm_sec_start_authorization (p_dev_rec));
        }
    }

    /* All required  security procedures already established */
    p_dev_rec->security_required &= ~(BTM_SEC_OUT_AUTHORIZE | BTM_SEC_IN_AUTHORIZE |
                                      BTM_SEC_OUT_AUTHENTICATE | BTM_SEC_IN_AUTHENTICATE |
                                      BTM_SEC_OUT_ENCRYPT | BTM_SEC_IN_ENCRYPT);

    BTM_TRACE_EVENT2 ("Security Manager: trusted:0x%04x%04x", p_dev_rec->trusted_mask[1], p_dev_rec->trusted_mask[0]);
    BTM_TRACE_EVENT0 ("Security Manager: access granted");

    return(BTM_SUCCESS);
}

/*******************************************************************************
**
** Function         btm_restore_mode
**
** Description      This function returns the security mode to previous setting
**                  if it was changed during bonding.
**
** Parameters:      void
**
*******************************************************************************/
static void btm_restore_mode(void)
{
    if (btm_cb.security_mode_changed)
    {
        btm_cb.security_mode_changed = FALSE;
        BTM_TRACE_DEBUG1("btm_restore_mode: Authen Enable -> %d", (btm_cb.security_mode == BTM_SEC_MODE_LINK));
        btsnd_hcic_write_auth_enable ((UINT8)(btm_cb.security_mode == BTM_SEC_MODE_LINK));
    }
}

/*******************************************************************************
**
** Function         btm_sec_start_authorization
**
** Description      This function is called to start authorization
**
** Returns          TRUE if started
**
*******************************************************************************/
static UINT8 btm_sec_start_authorization (tBTM_SEC_DEV_REC *p_dev_rec)
{
    UINT8    result;
    UINT8   *p_service_name = NULL;
    UINT8    service_id;

    if ((p_dev_rec->sec_flags & BTM_SEC_NAME_KNOWN)
        || (p_dev_rec->hci_handle == BTM_SEC_INVALID_HANDLE))
    {
        if (!btm_cb.api.p_authorize_callback)
            return(BTM_MODE_UNSUPPORTED);

        if (p_dev_rec->p_cur_service)
        {
#if BTM_SEC_SERVICE_NAME_LEN > 0
            if (p_dev_rec->is_originator)
                p_service_name = p_dev_rec->p_cur_service->orig_service_name;
            else
                p_service_name = p_dev_rec->p_cur_service->term_service_name;
#endif
            service_id = p_dev_rec->p_cur_service->service_id;
        }
        else
            service_id = 0;

        p_dev_rec->sec_state = BTM_SEC_STATE_AUTHORIZING;
        result = (*btm_cb.api.p_authorize_callback) (p_dev_rec->bd_addr,
                                                     p_dev_rec->dev_class,
                                                     p_dev_rec->sec_bd_name,
                                                     p_service_name,
                                                     service_id,
                                                     p_dev_rec->is_originator);
        if (result == BTM_SUCCESS)
        {
            p_dev_rec->sec_flags |= BTM_SEC_AUTHORIZED;
            p_dev_rec->sec_state = BTM_SEC_STATE_IDLE;
        }
        return(result);
    }
    btm_sec_start_get_name (p_dev_rec);
    return(BTM_CMD_STARTED);
}

/*******************************************************************************
**
** Function         btm_sec_collision_timeout
**
** Description      Encryption could not start because of the collision
**                  try to do it again
**
** Returns          Pointer to the TLE struct
**
*******************************************************************************/
static void btm_sec_collision_timeout (TIMER_LIST_ENT *p_tle)
{
    tBTM_STATUS status;

    BTM_TRACE_EVENT0 ("btm_sec_collision_timeout()");
    btm_cb.sec_collision_tle.param = 0;

    status = btm_sec_execute_procedure (btm_cb.p_collided_dev_rec);

    /* If result is pending reply from the user or from the device is pending */
    if (status != BTM_CMD_STARTED)
    {
        /* There is no next procedure or start of procedure failed, notify the waiting layer */
        if (btm_cb.p_collided_dev_rec->p_callback)
        {
            btm_sec_clear_orig_service (btm_cb.p_collided_dev_rec);
            (*btm_cb.p_collided_dev_rec->p_callback) (btm_cb.p_collided_dev_rec->bd_addr,
                                                      btm_cb.p_collided_dev_rec->p_ref_data, status);
            btm_cb.p_collided_dev_rec->p_callback = NULL;
        }
    }
}

/*******************************************************************************
**
** Function         btm_restore_pin_type
**
** Description      This function returns the PIN type to previous setting
**                  if it was changed during bonding.
**
** Parameters:      void
**
*******************************************************************************/
static void btm_restore_pin_type(void)
{
    if (btm_cb.pin_type_changed)
    {
        btm_cb.pin_type_changed = FALSE;
        btsnd_hcic_write_pin_type (btm_cb.cfg.pin_type);
    }
}

/*******************************************************************************
**
** Function         btm_sec_clear_orig_service
**
** Description      This function forgets the RFCOMM channel of the outgoing
**                  connection the security procedures were done for
**
** Returns          void
**
*******************************************************************************/
static void btm_sec_clear_orig_service (tBTM_SEC_DEV_REC *p_dev_rec)
{
    if (p_dev_rec->is_originator && p_dev_rec->p_cur_service
        && (p_dev_rec->p_cur_service->mx_proto_id == BTM_SEC_PROTO_RFCOMM))
        p_dev_rec->p_cur_service->orig_mx_chan_id = 0;
}

/*******************************************************************************
**
** Function         btm_read_trusted_mask
**
** Description      Get trusted mask for the peer device
**
** Parameters:      bd_addr   - Address of the device
**
** Returns          NULL, if the device record is not found.
**                  otherwise, the trusted mask
**
*******************************************************************************/
UINT32 *btm_read_trusted_mask (BD_ADDR bd_addr)
{
    tBTM_SEC_DEV_REC *p_dev_rec = btm_find_dev (bd_addr);

    if (p_dev_rec != NULL)
        return(p_dev_rec->trusted_mask);

    return(NULL);
}

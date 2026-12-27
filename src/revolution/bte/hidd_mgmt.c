/******************************************************************************
 *
 *  This file contains the management of the connection of the HID device.  The public
 *  release of the stack does not have this file; it was written for this
 *  project from the code of the game.
 *
 ******************************************************************************/

#include "bt_target.h"
#include "btu.h"
#include "hidd_api.h"
#include "hidd_int.h"

tHID_DEV_CTB  hd_cb;

/*******************************************************************************
**
** Function         hidd_proc_repage_timeout
**
** Description      This function handles the timeout of the timer that is started when a
**                  connection to the host failed; it tries again.
**
**
** Returns          void
**
*******************************************************************************/
void hidd_proc_repage_timeout (TIMER_LIST_ENT *p_tle)
{
    HIDD_TRACE_DEBUG0("hidd_proc_repage_timeout");

    hd_cb.conn_tries++;

    if (hidd_conn_initiate() != HID_SUCCESS)
    {
        if (hd_cb.conn_tries > HID_DEV_MAX_CONN_RETRY)
        {
            hd_cb.dev_state = HID_DEV_ST_NO_CONN;
            hd_cb.callback(HID_DEV_EVT_CLOSE, 0, NULL);
        }
        else
            btu_start_timer(&hd_cb.conn.timer_entry, BTU_TTYPE_USER_FUNC, HID_DEV_REPAGE_WIN);
    }
    else
        hd_cb.callback(HID_DEV_EVT_RETRYING, hd_cb.conn_tries, NULL);
}

/******************************************************************************
 *
 *  This file contains the power management of the HID device.  The public
 *  release of the stack does not have this file; it was written for this
 *  project from the code of the game.
 *
 ******************************************************************************/

#include <cstring>
#include "bt_target.h"
#include "btu.h"
#include "hcidefs.h"
#include "hidd_api.h"
#include "hidd_int.h"

/*******************************************************************************
**
** Function         hidd_pm_set_now
**
** Description      This function drives the power mode of the connection to a requested mode.
**                  A mode other than active can only be reached from active.
**
**
** Returns          BOOLEAN
**
*******************************************************************************/
BOOLEAN hidd_pm_set_now (tBTM_PM_PWR_MD *p_req_md)
{
    tBTM_PM_PWR_MD act = {0, 0, 0, 0, HCI_MODE_ACTIVE};
    UINT8          st = BTM_SUCCESS;

    /* Nothing to do while waiting for a change, or if the mode is right already */
    if (hd_cb.pm_busy ||
        ((p_req_md->mode == hd_cb.curr_mode) &&
         ((p_req_md->mode == HCI_MODE_ACTIVE) ||
          ((hd_cb.curr_interval >= p_req_md->min) && (hd_cb.curr_interval <= p_req_md->max)))))
    {
        hd_cb.final_md.mode = HIDD_PM_NO_MODE;
        return TRUE;
    }

    switch (p_req_md->mode)
    {
    case HCI_MODE_ACTIVE:
        if (hd_cb.curr_mode == HCI_MODE_SNIFF)
        {
            st = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, &act);
            hd_cb.pm_busy = TRUE;
        }
        else if (hd_cb.curr_mode == HCI_MODE_PARK)
        {
            st = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, &act);
            hd_cb.pm_busy = TRUE;
        }
        break;

    case HCI_MODE_SNIFF:
        if (hd_cb.curr_mode != HCI_MODE_ACTIVE)
            hidd_pm_set_now(&act);
        else
        {
            st = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, p_req_md);
            hd_cb.pm_busy = TRUE;
        }
        break;

    case HCI_MODE_PARK:
        if (hd_cb.curr_mode != HCI_MODE_ACTIVE)
            hidd_pm_set_now(&act);
        else
        {
            st = BTM_SetPowerMode(BTM_PM_SET_ONLY_ID, hd_cb.host_addr, p_req_md);
            hd_cb.pm_busy = TRUE;
        }
        break;
    }

    if ((st == BTM_SUCCESS) || (st == BTM_CMD_STARTED))
        return TRUE;

    st += HIDD_PM_ERR_BASE;
    if (hd_cb.callback)
        hd_cb.callback(HID_DEV_EVT_PM_FAILED, hd_cb.pm_state, &st);

    return FALSE;
}

/*******************************************************************************
**
** Function         hidd_pm_proc_mode_change
**
** Description      This function is called when the power mode of a connection changed.
**
**
** Returns          void
**
*******************************************************************************/
void hidd_pm_proc_mode_change (UINT8 hci_status, UINT8 mode, UINT16 interval)
{
    if (!hd_cb.reg_flag)
        return;

    hd_cb.pm_busy = FALSE;

    if (hci_status != HCI_SUCCESS)
    {
        if (hd_cb.callback)
            hd_cb.callback(HID_DEV_EVT_PM_FAILED, hd_cb.pm_state, &hci_status);
        return;
    }

    hd_cb.curr_mode = mode;
    hd_cb.curr_interval = interval;

    if (hd_cb.final_md.mode != HIDD_PM_NO_MODE)
    {
        /* If the requested mode is not reached yet, go on */
        if ((hd_cb.final_md.mode != mode) ||
            ((hd_cb.final_md.mode != HCI_MODE_ACTIVE) &&
             ((interval < hd_cb.final_md.min) || (interval > hd_cb.final_md.max))))
            hidd_pm_set_now(&hd_cb.final_md);
        else
            hd_cb.final_md.mode = HIDD_PM_NO_MODE;
    }
    else if (mode == HCI_MODE_ACTIVE)
    {
        /* The host woke us up */
        memcpy(&hd_cb.final_md, &hd_cb.busy_md, sizeof(tBTM_PM_PWR_MD));
        hidd_pm_set_now(&hd_cb.busy_md);
        hd_cb.pm_state = HIDD_PM_ST_BUSY;

        hd_cb.idle_tle.param = (TIMER_PARAM_TYPE)hidd_pm_inact_timeout;
        btu_start_timer(&hd_cb.idle_tle, BTU_TTYPE_USER_FUNC, HID_DEV_INACT_TIMEOUT);
    }

    if (hd_cb.callback)
        hd_cb.callback(HID_DEV_EVT_MODE_CHG, mode, &interval);
}

/*******************************************************************************
**
** Function         hidd_pm_inact_timeout
**
** Description      This function sets the power mode of an idle connection after there was no
**                  activity for some time.
**
**
** Returns          void
**
*******************************************************************************/
void hidd_pm_inact_timeout (TIMER_LIST_ENT *p_tle)
{
    memcpy(&hd_cb.final_md, &hd_cb.idle_md, sizeof(tBTM_PM_PWR_MD));
    hidd_pm_set_now(&hd_cb.idle_md);
    hd_cb.pm_state = HIDD_PM_ST_IDLE;
}

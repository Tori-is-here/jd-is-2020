/******************************************************************************
 *
 *  This file contains the functions of the background service discovery of
 *  the Bluetooth Manager.  The public release of the stack does not have this
 *  file; it was written for this project from the code of the game.
 *
 ******************************************************************************/

#include <cstring>
#include "bt_types.h"
#include "bt_target.h"
#include "btu.h"
#include "btm_int.h"
#include "sdp_api.h"

/*******************************************************************************
**
** Function         btm_discovery_db_init
**
** Description      This function clears the control block of the background
**                  service discovery and prepares its discovery database
**
** Returns          void
**
*******************************************************************************/
void btm_discovery_db_init (void)
{
    btm_cb.p_discovery_db = (tSDP_DISCOVERY_DB *) btm_cb.discovery.db_buf;
    memset (&btm_cb.discovery, 0, sizeof (tBTM_DISCOVERY_VAR_ST));

    /* By default, look for all services that can be browsed */
    btm_cb.discovery.num_uuid          = 1;
    btm_cb.discovery.uuid[0].len       = LEN_UUID_16;
    btm_cb.discovery.uuid[0].uu.uuid16 = UUID_SERVCLASS_PUBLIC_BROWSE_GROUP;

    SDP_InitDiscoveryDb (btm_cb.p_discovery_db, BTM_DISCOVERY_DB_SIZE, 1,
                         btm_cb.discovery.uuid, 0, NULL);
}

/*******************************************************************************
**
** Function         btm_discovery_db_reset
**
** Description      This function ends a running discovery and brings the
**                  discovery database back to its initial state
**
** Returns          void
**
*******************************************************************************/
void btm_discovery_db_reset (void)
{
    tBTM_CMPL_CB  *p_cb;

    btu_stop_timer (&btm_cb.discovery.timer_entry);

    if (btm_cb.discovery.busy)
    {
        p_cb = btm_cb.discovery.p_cmpl_cb;

        btm_cb.discovery.busy      = FALSE;
        btm_cb.discovery.p_cmpl_cb = NULL;

        if (p_cb)
            (*p_cb) (NULL);
    }

    btm_discovery_db_init();
}

/*******************************************************************************
**
** Function         btm_discovery_timeout
**
** Description      This function is called when the timer of the service
**                  discovery expires
**
** Returns          void
**
*******************************************************************************/
void btm_discovery_timeout (void)
{
}

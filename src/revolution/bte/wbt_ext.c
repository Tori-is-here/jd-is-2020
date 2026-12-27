/******************************************************************************
 *
 *  This file contains the WIDCOMM extensions.  The public
 *  release of the stack does not have this file; it was written for this
 *  project from the code of the game.
 *
 ******************************************************************************/

#include <cstring>
#include "bt_target.h"
#include "hcidefs.h"
#include "sdp_api.h"
#include "wbt_ext.h"

/*******************************************************************************
**
** Function         WBT_ExtCreateRecord
**
** Description      This function creates the extension record of this device.  The attributes
**                  are added to the primary device identification record; when there is
**                  none yet, one is set first.
**
**
** Returns          BOOLEAN
**
*******************************************************************************/
BOOLEAN WBT_ExtCreateRecord(void)
{
    volatile UINT32     handle = 0;         /* volatile: the store before the failed return is kept */
    UINT8               version[2];
    UINT16              browse_list = UUID_SERVCLASS_PUBLIC_BROWSE_GROUP;
    tSDP_DI_GET_RECORD  di_get;

    if (SDP_GetLocalDiRecord(&di_get, (UINT32 *)&handle) != SDP_SUCCESS)
    {
        tSDP_DI_RECORD *p_rec = &di_get.rec;

        memset(p_rec, 0, sizeof(tSDP_DI_RECORD));
        p_rec->vendor = LMP_COMPID_BROADCOM;
        p_rec->vendor_id_source = DI_VENDOR_ID_SOURCE_BTSIG;
        p_rec->primary_record = TRUE;

        if (SDP_SetLocalDiRecord(p_rec, (UINT32 *)&handle) != SDP_SUCCESS)
        {
            handle = 0;
            return FALSE;
        }
    }

    SDP_AddUuidSequence(handle, ATTR_ID_BROWSE_GROUP_LIST, 1, &browse_list);

    /* version 0.1 */
    version[0] = 0;
    version[1] = 1;
    SDP_AddAttribute(handle, WBT_ATTR_ID_EXT, UINT_DESC_TYPE, 2, version);

    return TRUE;
}

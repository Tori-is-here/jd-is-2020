/******************************************************************************
 *
 *  This file contains the interface of the device side of the Human Interface
 *  Device profile.  The public release of the stack does not have this file;
 *  it was written for this project from the code of the game.
 *
 ******************************************************************************/

#ifndef HIDD_API_H
#define HIDD_API_H

#include "hiddefs.h"

/* Events of the callback */
enum
{
    HID_DEV_EVT_OPEN,           /* Connected to the host */
    HID_DEV_EVT_CLOSE,          /* Connection with the host is closed */
    HID_DEV_EVT_RETRYING,       /* Lost connection is being re-connected; data: number of tries */
    HID_DEV_EVT_MODE_CHG,       /* The power mode changed; data: mode, pdata: UINT16 interval */
    HID_DEV_EVT_PM_FAILED       /* The power mode was not changed; data: state, pdata: UINT8 reason */
};

typedef void (tHID_DEV_HOST_CALLBACK) (UINT8 event, UINT32 data, void *pdata);

#ifdef __cplusplus
extern "C"
{
#endif

/*******************************************************************************
**
** Function         HID_DevInit
**
** Description      This function initializes the control block and trace variable
**
** Returns          void
**
*******************************************************************************/
extern void HID_DevInit (void);

#ifdef __cplusplus
}
#endif

#endif  /* HIDD_API_H */

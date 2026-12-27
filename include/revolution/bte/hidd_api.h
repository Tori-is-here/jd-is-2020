/******************************************************************************
 *
 *  This file contains the interface of the device side of the Human Interface
 *  Device profile.  The public release of the stack does not have this file;
 *  it was written for this project from the code of the game.
 *
 ******************************************************************************/

#ifndef HIDD_API_H
#define HIDD_API_H

#include "bt_types.h"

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

/******************************************************************************
 *
 *  This file contains the interface of the Generic Access Profile.  The public
 *  release of the stack does not have this file; it was written for this
 *  project from the code of the game.
 *
 ******************************************************************************/

#ifndef GAP_API_H
#define GAP_API_H

#include "bt_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*******************************************************************************
**
** Function         GAP_Init
**
** Description      This function initializes the control block and trace variable
**
** Returns          void
**
*******************************************************************************/
extern void GAP_Init (void);

#ifdef __cplusplus
}
#endif

#endif  /* GAP_API_H */

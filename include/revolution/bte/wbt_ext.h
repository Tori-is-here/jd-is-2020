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
 *  This file contains the interface to the WIDCOMM extensions, a record of the
 *  service database by which two devices of this stack know each other.
 *
 ******************************************************************************/
#ifndef WBT_EXT_H
#define WBT_EXT_H

#include "sdp_api.h"

#define WBT_ATTR_ID_EXT         0x8001      /* attribute of the extension record: version */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
**
** Function         WBT_ExtCreateRecord
**
** Description      This function creates the extension record of this device.
**
** Returns          TRUE if the attributes were added to the record, FALSE if
**                  a device identification record was set
**
*******************************************************************************/
extern BOOLEAN WBT_ExtCreateRecord(void);

#ifdef __cplusplus
}
#endif

#endif /* WBT_EXT_H */

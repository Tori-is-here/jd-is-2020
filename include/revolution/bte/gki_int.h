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
#ifndef GKI_INT_H
#define GKI_INT_H

#include <revolution/os.h>

#include "gki_common.h"

#define GKI_MAX_INTERRUPT_DEPTH 20

/* OS specific variables: the interrupt states to restore when GKI_disable() is nested */
typedef struct
{
    UINT8       int_depth;
    BOOL        int_state[GKI_MAX_INTERRUPT_DEPTH];
} tGKI_OS;

/* Contains common control block as well as OS specific variables */
typedef struct
{
    tGKI_OS     os;
    tGKI_COM_CB com;
} tGKI_CB;

#ifdef __cplusplus
extern "C" {
#endif

GKI_API extern tGKI_CB  gki_cb;

#ifdef __cplusplus
}
#endif

#endif

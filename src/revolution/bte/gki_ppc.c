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
#include "gki_int.h"

#include <cstring>

tGKI_CB gki_cb;

void App_MEMfree(void* p_mem);
void* App_MEMalloc(u32 size);

/* BTU_TASK is the only task of the Wii version, and runs from interrupts */

void GKI_init(void)
{
    memset(&gki_cb, 0, sizeof(gki_cb));

    gki_buffer_init();
    gki_timers_init();

    gki_cb.com.OSRdyTbl[BTU_TASK]  = TASK_READY;
    gki_cb.com.OSTName[BTU_TASK]   = NULL;
    gki_cb.com.OSWaitTmr[BTU_TASK] = 0;
    gki_cb.com.OSWaitEvt[BTU_TASK] = 0;

    gki_cb.os.int_depth = 0;
    gki_cb.os.int_state[gki_cb.os.int_depth] = OSEnableInterrupts();
    gki_cb.os.int_depth++;
}

void GKI_shutdown(void)
{
    GKI_disable();
    gki_cb.com.OSRdyTbl[BTU_TASK] = TASK_DEAD;
    GKI_enable();

    while (gki_cb.os.int_depth != 0)
    {
        GKI_enable();
    }
}

void GKI_run(void *p_task_id)
{
}

void GKI_sched_lock(void)
{
}

void GKI_sched_unlock(void)
{
}

void GKI_delay(UINT32 timeout)
{
}

UINT8 GKI_send_event(UINT8 task_id, UINT16 event)
{
    if (task_id >= GKI_MAX_TASKS)
        return (GKI_FAILURE);

    GKI_disable();
    gki_cb.com.OSWaitEvt[task_id] |= event;
    GKI_enable();

    return (GKI_SUCCESS);
}

UINT8 GKI_get_taskid(void)
{
    return (BTU_TASK);
}

void GKI_enable(void)
{
    gki_cb.os.int_depth--;
    OSRestoreInterrupts(gki_cb.os.int_state[gki_cb.os.int_depth]);
}

void GKI_disable(void)
{
    gki_cb.os.int_state[gki_cb.os.int_depth] = OSDisableInterrupts();
    gki_cb.os.int_depth++;
}

void GKI_exception(UINT16 code, char *msg)
{
}

void *GKI_os_malloc(UINT32 size)
{
    void *p_mem = App_MEMalloc(size);

    if (p_mem == NULL)
        return (NULL);

    return (p_mem);
}

void GKI_os_free(void *p_mem)
{
    App_MEMfree(p_mem);
}

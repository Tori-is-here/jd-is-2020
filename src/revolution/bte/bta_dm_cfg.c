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
 *  This file contains compile-time configurable constants for the device
 *  manager.
 *
 ******************************************************************************/

#include "bt_target.h"
#include "bta_sys.h"
#include "bta_api.h"
#include "bta_dm_int.h"

#define BTA_DM_LINK_POLICY_SETTINGS    (HCI_ENABLE_MASTER_SLAVE_SWITCH | HCI_ENABLE_HOLD_MODE | HCI_ENABLE_SNIFF_MODE | HCI_ENABLE_PARK_MODE)

/* page timeout in 625uS */
#define BTA_DM_PAGE_TIMEOUT    8192

/* link supervision timeout in 625uS */
#define BTA_DM_LINK_TIMEOUT    5000

/* class of this device */
#define BTA_DM_COD {0x40, 0x02, 0x04}

const tBTA_DM_CFG bta_dm_cfg =
{
    BTA_DM_COD,
    /* link policy settings */
    BTA_DM_LINK_POLICY_SETTINGS,
    /* page timeout in 625uS */
    BTA_DM_PAGE_TIMEOUT,
    /* link supervision timeout in 625uS*/
    BTA_DM_LINK_TIMEOUT
};

#define BTA_DM_NUM_RM_ENTRY    2

/* app ids of the PAN service */
#define BTUI_PAN_ID_NAP     1
#define BTUI_PAN_ID_GN      2

/* First element is always for SYS:
   app_id = # of entries table, cfg is
   device scatternet support */
const tBTA_DM_RM bta_dm_rm_cfg[] =
{
    {BTA_ID_SYS, BTA_DM_NUM_RM_ENTRY, BTA_DM_PARTIAL_SCATTERNET},
    {BTA_ID_PAN, BTUI_PAN_ID_NAP, BTA_MASTER_ROLE_ONLY},
    {BTA_ID_PAN, BTUI_PAN_ID_GN, BTA_MASTER_ROLE_ONLY},
    {BTA_ID_AV,  BTA_ALL_APP_ID, BTA_MASTER_ROLE_PREF}
};

tBTA_DM_RM *p_bta_dm_rm_cfg = (tBTA_DM_RM *)&bta_dm_rm_cfg;

#define BTA_DM_NUM_COMPRESS_ENTRY   5

/* First element is always for SYS: app_id = # of entries table */
const tBTA_DM_COMPRESS bta_dm_compress_cfg[] =
{
    {BTA_ID_SYS, BTA_DM_NUM_COMPRESS_ENTRY, 0},
    {BTA_ID_FTC, BTA_ALL_APP_ID, BTA_DM_COMPRESS_ALLOWED},
    {BTA_ID_FTS, BTA_ALL_APP_ID, BTA_DM_COMPRESS_ALLOWED},
    {BTA_ID_OPC, BTA_ALL_APP_ID, BTA_DM_COMPRESS_ALLOWED},
    {BTA_ID_OPS, BTA_ALL_APP_ID, BTA_DM_COMPRESS_ALLOWED},
    {BTA_ID_AV,  BTA_ALL_APP_ID, BTA_DM_COMPRESS_BLOCKED}
};

tBTA_DM_COMPRESS *p_bta_dm_compress_cfg = (tBTA_DM_COMPRESS *)&bta_dm_compress_cfg;

/* number of entries in bta_dm_pm_cfg except the first: no service uses a power saving mode by itself */
#define BTA_DM_NUM_PM_ENTRY         0

const tBTA_DM_PM_CFG bta_dm_pm_cfg[] =
{
  {BTA_ID_SYS, BTA_DM_NUM_PM_ENTRY, 0}
};

const tBTA_DM_PM_SPEC bta_dm_pm_spec[] =
{
 {
  (BTA_DM_PM_SNIFF | BTA_DM_PM_PARK),                           /* allow park & sniff */
  {
      {{BTA_DM_PM_SNIFF,  5000},   {BTA_DM_PM_NO_ACTION, 0}},   /* conn open sniff  */
      {{BTA_DM_PM_NO_PREF,   0},   {BTA_DM_PM_NO_ACTION, 0}},   /* conn close  */
      {{BTA_DM_PM_NO_ACTION, 0},   {BTA_DM_PM_NO_ACTION, 0}},   /* app open */
      {{BTA_DM_PM_NO_ACTION, 0},   {BTA_DM_PM_NO_ACTION, 0}},   /* app close */
      {{BTA_DM_PM_NO_ACTION, 0},   {BTA_DM_PM_NO_ACTION, 0}},   /* sco open  */
      {{BTA_DM_PM_SNIFF,  5000},   {BTA_DM_PM_NO_ACTION, 0}},   /* sco close sniff  */
      {{BTA_DM_PM_NO_ACTION, 0},   {BTA_DM_PM_NO_ACTION, 0}},   /* idle */
      {{BTA_DM_PM_NO_ACTION, 0},   {BTA_DM_PM_NO_ACTION, 0}},   /* busy */
      {{BTA_DM_PM_RETRY,  5000},   {BTA_DM_PM_NO_ACTION, 0}}    /* mode change retry */
  }
 }
};

const tBTM_PM_PWR_MD bta_dm_pm_md[] =
{
/* max interval, min interval, attempt, timeout */
  {400, 200, 4, 4, BTM_PM_MD_SNIFF},    /* BTA_DM_PM_SNIFF_IDX */
  {800, 400, 0, 0, BTM_PM_MD_PARK}      /* BTA_DM_PM_PARK_IDX */
};

tBTA_DM_PM_CFG *p_bta_dm_pm_cfg = (tBTA_DM_PM_CFG *)&bta_dm_pm_cfg;
tBTA_DM_PM_SPEC *p_bta_dm_pm_spec = (tBTA_DM_PM_SPEC *)&bta_dm_pm_spec;
tBTM_PM_PWR_MD *p_bta_dm_pm_md = (tBTM_PM_PWR_MD *)&bta_dm_pm_md;

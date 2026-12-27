#ifndef BUILDCFG_H
#define BUILDCFG_H

/* Settings of the Wii version of the stack. Everything that is not set here has its default from bt_target.h. */

/* GKI */
#define BTU_TASK                    2
#define GKI_MAX_TASKS               8
#define GKI_NUM_TIMERS              2
#define GKI_NUM_FIXED_BUF_POOLS     5
#define GKI_NUM_TOTAL_BUF_POOLS     9
#define GKI_BUF0_SIZE               64
#define GKI_BUF0_MAX                48
#define GKI_BUF1_SIZE               128
#define GKI_BUF1_MAX                26
#define GKI_BUF2_SIZE               660
#define GKI_BUF2_MAX                45
#define GKI_BUF3_SIZE               1800
#define GKI_BUF3_MAX                30
#define GKI_BUF4_SIZE               0x2000
#define GKI_BUF4_MAX                9
#define GKI_DEF_BUFPOOL_PERM_MASK   0xfff0
#define GKI_ENABLE_BUF_CORRUPTION_CHECK TRUE
#define GKI_USE_DYNAMIC_BUFFERS     FALSE
#define GKI_DYNAMIC_MEMORY          FALSE
#define GKI_DEBUG                   FALSE

/* HCI transport */
#define HCI_CMD_TO_LOWER(p)         bte_hcisu_send((BT_HDR *)(p), BT_EVT_TO_LM_HCI_CMD);
#define HCI_ACL_DATA_TO_LOWER(p)    bte_hcisu_send((BT_HDR *)(p), BT_EVT_TO_LM_HCI_ACL);
#define HCI_SCO_DATA_TO_LOWER(p)    bte_hcisu_send((BT_HDR *)(p), BT_EVT_TO_LM_HCI_SCO);

/* Profiles and Bluetooth 4 features that this version does not have */
#define BTA_AG_INCLUDED             FALSE
#define BTA_PAN_INCLUDED            FALSE
#define BTA_FS_INCLUDED             FALSE
#define BTA_AR_INCLUDED             FALSE
#define BTA_AV_INCLUDED             FALSE
#define BTA_HL_INCLUDED             FALSE
#define BTA_JV_INCLUDED             FALSE
#define BTA_GATT_INCLUDED           FALSE
#define HL_INCLUDED                 FALSE
#define PAN_INCLUDED                FALSE
#define BNEP_INCLUDED               FALSE
#define AVDT_INCLUDED               FALSE
#define AVCT_INCLUDED               FALSE
#define AVRC_INCLUDED               FALSE
#define A2D_INCLUDED                FALSE
#define MCA_INCLUDED                FALSE
#define SMP_INCLUDED                FALSE
#define BLE_INCLUDED                FALSE
#define GATT_INCLUDED               FALSE

/* Number of connections */
#define BT_1SEC_TIMEOUT             1
#define MAX_ACL_CONNECTIONS         4
#define MAX_L2CAP_CHANNELS          10
#define MAX_L2CAP_CLIENTS           8
#define L2CAP_LINK_INACTIVITY_TOUT  2
#define L2CAP_DESIRED_LINK_ROLE     HCI_ROLE_MASTER
#define MAX_RFC_PORTS               5
#define MAX_BD_CONNECTIONS          1

/* Serial port emulation: receive and transmit limits in bytes and buffers */
#define PORT_RX_LOW_WM              5000
#define PORT_RX_HIGH_WM             8000
#define PORT_RX_CRITICAL_WM         12000
#define PORT_RX_BUF_LOW_WM          8
#define PORT_RX_BUF_HIGH_WM         16
#define PORT_TX_HIGH_WM             8000
#define PORT_TX_CRITICAL_WM         10000
#define PORT_TX_BUF_HIGH_WM         16
#define PORT_TX_BUF_CRITICAL_WM     22

/* The port functions do not lock the scheduler in this version */
#define PORT_SCHEDULE_LOCK
#define PORT_SCHEDULE_UNLOCK

/* Link manager and security */
#define BTM_MAX_LOC_BD_NAME_LEN     31
#define BTM_MAX_REM_BD_NAME_LEN     64
#define BTM_USE_DEF_LOCAL_NAME      FALSE
#define BTM_INQ_DB_SIZE             12
#define BTM_MAX_SCO_LINKS           3
#define BTM_SEC_MAX_DEVICE_RECORDS  16
#define BTM_SEC_MAX_SERVICE_RECORDS 24
#define BTM_SEC_MAX_SERVICES        46
#define BTM_BUSY_LEVEL_CHANGE_INCLUDED FALSE
#define BTM_EIR_SERVER_INCLUDED     FALSE
#define BTM_EIR_CLIENT_INCLUDED     FALSE
#define BTM_OOB_INCLUDED            FALSE
#define BTM_SSR_INCLUDED            FALSE
#define BTM_DISC_DURING_RS          FALSE

/* Service discovery */
#define HID_HOST_MAX_DEVICES        16
#define HID_HOST_MAX_CONN_RETRY     0
#define SDP_MAX_ATTR_LEN            80
#define SDP_MAX_ATTR_FILTERS        12
#define SDP_MAX_PAD_LEN             350
#define SDP_MAX_LIST_BYTE_COUNT     1000
#define SDP_RAW_DATA_INCLUDED       FALSE
#define SDP_DEBUG_RAW               FALSE
#define SDP_BROWSE_PLUS             FALSE
#define SDP_POOL_ID                 GKI_POOL_ID_2

/* Traces */
#define ANDROID_USE_LOGCAT          FALSE
#define ANDROID_APP_INCLUDED        FALSE
#define LINUX_GKI_INCLUDED          FALSE
#define LINUX_DRV_INCLUDED          FALSE
#define LINUX_OS                    FALSE
#define BT_USE_TRACES               TRUE
#define HCI_INITIAL_TRACE_LEVEL     BT_TRACE_LEVEL_NONE
#define BTM_INITIAL_TRACE_LEVEL     BT_TRACE_LEVEL_NONE
#define L2CAP_INITIAL_TRACE_LEVEL   BT_TRACE_LEVEL_NONE
#define RFCOMM_INITIAL_TRACE_LEVEL  BT_TRACE_LEVEL_DEBUG
#define SDP_INITIAL_TRACE_LEVEL     BT_TRACE_LEVEL_NONE
#define GAP_INITIAL_TRACE_LEVEL     BT_TRACE_LEVEL_NONE
#define HID_INITIAL_TRACE_LEVEL     BT_TRACE_LEVEL_NONE
#define APPL_INITIAL_TRACE_LEVEL    BT_TRACE_LEVEL_NONE

#endif

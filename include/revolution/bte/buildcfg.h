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

#endif

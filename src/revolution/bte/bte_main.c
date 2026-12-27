#include <revolution/os.h>

#include "bt_target.h"

#include "bta_api.h"
#include "btu.h"
#include "gki.h"
#include "hcisu.h"

tHCISU_H2_CFG bte_hcisu_h2_cfg = {0x0A5C, 0x2101};

extern volatile BOOL wait4hci;

typedef void (tBTE_APPINFO)(tBTA_STATUS status);

static tBTE_APPINFO* _bte_app_info;
BOOLEAN bte_log_disabled;

static u8 __BTUInterruptHandlerStack[0x1000] __attribute__((aligned(32)));
static OSAlarm _bte_alarm;

/* Runs the stack every two milliseconds, on a stack of its own */
void BTUInterruptHandler(OSAlarm* alarm, OSContext* context) {
    OSSwitchFiber((u32)btu_task_msg_handler, (u32)(__BTUInterruptHandlerStack + sizeof(__BTUInterruptHandlerStack)));
}

tBTA_STATUS BTA_Init(void) {
    _bte_app_info = NULL;

    GKI_init();
    GKI_enable();
    BTE_Init();

    p_hcisu_if = &hcisu_h2;
    p_hcisu_cfg = (void*)&bte_hcisu_h2_cfg;
    bte_hcisu_task(0);

    while (wait4hci) {
        GKI_delay(100);
    }

    btu_task_init();

    OSCreateAlarm(&_bte_alarm);
    OSSetPeriodicAlarm(&_bte_alarm, OSGetTime(), OSMillisecondsToTicks(2), BTUInterruptHandler);
    GKI_run(0);

    while (!BTA_DmIsDeviceUp()) {
        GKI_delay(2000);
    }

    return BTA_SUCCESS;
}

void BTA_CleanUp(tBTE_APPINFO* p_cback) {
    _bte_app_info = p_cback;

    OSCancelAlarm(&_bte_alarm);
    bte_hcisu_close();
    GKI_shutdown();
}

void bta_usb_close_evt(INT8 status) {
    if (_bte_app_info != NULL) {
        if (status >= 0) {
            _bte_app_info(BTA_SUCCESS);
        } else {
            _bte_app_info(BTA_FAILURE);
        }
    }
}

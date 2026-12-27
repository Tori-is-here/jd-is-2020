#include "bt_target.h"
#include "gki.h"
#include "hcisu.h"

void* p_hcisu_cfg;
const tHCISU_IF* p_hcisu_if;

/* Hands a message to the controller */
void bte_hcisu_send(BT_HDR* p_msg, UINT16 event) {
    p_msg->event = event;

    if (p_hcisu_if != NULL) {
        p_hcisu_if->send(p_msg);
    } else {
        GKI_freebuf(p_msg);
    }
}

/* Starts the transport */
void bte_hcisu_task(UINT32 params) {
    if (p_hcisu_if != NULL) {
        if (p_hcisu_if->init != NULL) {
            p_hcisu_if->init(BTU_TASK, 1, 0x800);
        }

        if (p_hcisu_if->open != NULL) {
            p_hcisu_if->open(p_hcisu_cfg);
        }
    }
}

void bte_hcisu_close(void) {
    if (p_hcisu_if != NULL && p_hcisu_if->close != NULL) {
        p_hcisu_if->close();
    }
}

/* Called on its own stack by the USB callbacks for every message of the controller */
void bta_ci_hci_msg_handler(void* p_msg) {
    GKI_send_msg(BTU_TASK, TASK_MBOX_0, p_msg);
}

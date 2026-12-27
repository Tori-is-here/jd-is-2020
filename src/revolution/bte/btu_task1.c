#include <revolution/os.h>

#include "bt_target.h"

#include "bta_sys.h"
#include "btm_int.h"
#include "btu.h"
#include "gki.h"
#include "hidh_int.h"
#include "l2c_int.h"
#include "port_int.h"
#include "rfc_int.h"
#include "sdpint.h"

tBTU_CB btu_cb;

static UINT8 _btu_nest_count = 1;
static BOOL execute_btu = TRUE;
static UINT32 _btu_last_timer_tick;
static UINT32 _btu_g_count;

void BTE_InitStack(void);

void btu_task_init(void) {
    _btu_nest_count = 1;
    execute_btu = TRUE;
    _btu_g_count = 0;
    _btu_last_timer_tick = 0;

    btu_init_core();
    BTE_InitStack();
    bta_sys_init();
}

/* Called by the alarm: works off the messages, and the timers after every 500 calls */
void btu_task_msg_handler(void) {
    UINT16 event;
    BT_HDR* p_msg;
    UINT16 mask;
    UINT8 i;
    BOOLEAN handled;
    BOOLEAN done = FALSE;

    OSGetTime();
    _btu_g_count++;

    GKI_disable();

    if (execute_btu) {
        execute_btu = FALSE;
        _btu_nest_count = 1;
    } else {
        _btu_nest_count++;
        GKI_enable();
        return;
    }

    GKI_enable();

    event = TASK_MBOX_0_EVT_MASK | TASK_MBOX_2_EVT_MASK;

    if (_btu_g_count > _btu_last_timer_tick + 500) {
        _btu_last_timer_tick = _btu_g_count;
        event |= TIMER_0_EVT_MASK | TIMER_1_EVT_MASK;
    }

    while (!done) {
        done = TRUE;

        if (event & TASK_MBOX_0_EVT_MASK) {
            /* Process all messages in the queue */
            while ((p_msg = (BT_HDR*)GKI_read_mbox(BTU_HCI_RCV_MBOX)) != NULL) {
                done = FALSE;

                /* Determine the input message type. */
                mask = p_msg->event & BT_EVT_MASK;
                switch (mask) {
                case BT_EVT_TO_BTU_HCI_ACL:
                    /* All Acl Data goes to L2CAP */
                    l2c_rcv_acl_data(p_msg);
                    break;

                case BT_EVT_TO_BTU_L2C_SEG_XMIT:
                    /* L2CAP segment transmit complete */
                    l2c_link_segments_xmitted(p_msg);
                    break;

                case BT_EVT_TO_BTU_HCI_SCO:
                    btm_route_sco_data(p_msg);
                    break;

                case BT_EVT_TO_BTU_HCI_EVT:
                    btu_hcif_process_event(p_msg);
                    GKI_freebuf(p_msg);
                    break;

                case BT_EVT_TO_BTU_HCI_CMD:
                    btu_hcif_send_cmd(p_msg);
                    break;

                default:
                    for (i = 0, handled = FALSE; !handled && i < BTU_MAX_REG_EVENT; i++) {
                        if (btu_cb.event_reg[i].event_cb != NULL && mask == btu_cb.event_reg[i].event_range) {
                            if (btu_cb.event_reg[i].event_cb) {
                                btu_cb.event_reg[i].event_cb(p_msg);
                                handled = TRUE;
                            }
                        }
                    }

                    if (!handled) {
                        GKI_freebuf(p_msg);
                    }
                    break;
                }
            }
        }

        if (event & TIMER_0_EVT_MASK) {
            TIMER_LIST_ENT* p_tle;

            GKI_update_timer_list(&btu_cb.timer_queue, 1);
            event &= ~TIMER_0_EVT_MASK;

            while (btu_cb.timer_queue.p_first && !btu_cb.timer_queue.p_first->ticks) {
                done = FALSE;
                p_tle = btu_cb.timer_queue.p_first;
                GKI_remove_from_timer_list(&btu_cb.timer_queue, p_tle);

                switch (p_tle->event) {
                case BTU_TTYPE_BTM_DEV_CTL:
                    btm_dev_timeout(p_tle);
                    break;

                case BTU_TTYPE_BTM_ACL:
                    btm_acl_timeout(p_tle);
                    break;

                case BTU_TTYPE_L2CAP_LINK:
                case BTU_TTYPE_L2CAP_CHNL:
                case BTU_TTYPE_L2CAP_HOLD:
                    l2c_process_timeout(p_tle);
                    break;

                case BTU_TTYPE_SDP:
                    sdp_conn_timeout((tCONN_CB*)p_tle->param);
                    break;

                case BTU_TTYPE_BTM_RMT_NAME:
                    btm_inq_rmt_name_failed();
                    break;

                case BTU_TTYPE_BTM_DISCOVERY:
                    btm_discovery_timeout();
                    break;

                case BTU_TTYPE_RFCOMM_MFC:
                case BTU_TTYPE_RFCOMM_PORT:
                    rfcomm_process_timeout(p_tle);
                    break;

                case BTU_TTYPE_BTU_CMD_CMPL:
                    btu_hcif_cmd_timeout();
                    break;

                case BTU_TTYPE_HID_HOST_REPAGE_TO:
                    hidh_proc_repage_timeout(p_tle);
                    break;

                case BTU_TTYPE_USER_FUNC:
                    ((tBTU_TIMER_CALLBACK)p_tle->param)(p_tle);
                    break;

                default:
                    for (i = 0, handled = FALSE; !handled && i < BTU_MAX_REG_TIMER; i++) {
                        if (btu_cb.timer_reg[i].timer_cb != NULL && btu_cb.timer_reg[i].p_tle == p_tle) {
                            btu_cb.timer_reg[i].timer_cb(p_tle);
                            handled = TRUE;
                        }
                    }
                    break;
                }
            }
        }

        if (event & TASK_MBOX_2_EVT_MASK) {
            while ((p_msg = (BT_HDR*)GKI_read_mbox(TASK_MBOX_2)) != NULL) {
                done = FALSE;
                bta_sys_event(p_msg);
            }
        }

        if (event & TIMER_1_EVT_MASK) {
            event &= ~TIMER_1_EVT_MASK;
            bta_sys_timer_update();
        }

        if (event & EVENT_MASK(APPL_EVT_7)) {
            break;
        }
    }

    execute_btu = TRUE;
}

/* Starts (or restarts) a timer of the BTU task, in seconds */
void btu_start_timer(TIMER_LIST_ENT* p_tle, UINT16 type, UINT32 timeout) {
    GKI_remove_from_timer_list(&btu_cb.timer_queue, p_tle);

    p_tle->event = type;
    p_tle->ticks = timeout;

    GKI_add_to_timer_list(&btu_cb.timer_queue, p_tle);
}

void btu_stop_timer(TIMER_LIST_ENT* p_tle) {
    GKI_remove_from_timer_list(&btu_cb.timer_queue, p_tle);
}

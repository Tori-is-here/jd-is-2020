#include "bt_target.h"
#include "btu.h"
#include "gki.h"
#include "hcidefs.h"
#include "hcisu.h"
#include "l2c_int.h"
#include "uusb.h"

/* USB ports with received data: events, ACL data and SCO data */
#define HCISU_H2_NUM_PORTS 3

/* Types of messages */
#define HCISU_MSG_ACL 2
#define HCISU_MSG_SCO 3
#define HCISU_MSG_EVT 4

/* States of a port */
enum {
    HCISU_H2_MSGTYPE_ST,
    HCISU_H2_LEN_ST,
    HCISU_H2_IGNORE_LEN_ST,
    HCISU_H2_DATA_ST,
    HCISU_H2_IGNORE_ST
};

/* States of the transport */
#define HCISU_H2_CLOSED 0
#define HCISU_H2_OPENED 2

typedef struct {
    BT_HDR* p_rcv_msg[HCISU_H2_NUM_PORTS];
    UINT16 rcv_len[HCISU_H2_NUM_PORTS];
    UINT16 port_events;
    UINT8 rcv_msg_type[HCISU_H2_NUM_PORTS];
    UINT8 prev_byte[HCISU_H2_NUM_PORTS];
    UINT8 rcv_state[HCISU_H2_NUM_PORTS];
    UINT8 unk1D;
    UINT8 state;
    UINT8 btu_task_id;
    UINT8 hcisu_task_id;
} tHCISU_H2_CB;

static tHCISU_H2_CB hcisu_h2_cb;

/* Length of the header of each type of message, and the event that BTU gets for it */
static const UINT8 hcisu_preamble_table[] = {
    HCIC_PREAMBLE_SIZE,
    HCI_DATA_PREAMBLE_SIZE,
    HCI_SCO_PREAMBLE_SIZE,
    HCIE_PREAMBLE_SIZE,
};

static const UINT16 hcisu_msg_evt_table[] = {
    BT_EVT_TO_BTU_HCIT_ERR,
    BT_EVT_TO_BTU_HCI_ACL,
    BT_EVT_TO_BTU_HCI_SCO,
    BT_EVT_TO_BTU_HCI_EVT,
};

static void hcisu_h2_init(UINT8 btu_task_id, UINT8 hcisu_task_id, UINT16 port_events);
static BOOLEAN hcisu_h2_open(void* p_cfg);
static void hcisu_h2_close(void);
static BOOLEAN hcisu_h2_send(BT_HDR* p_msg);
static UINT32 hcisu_h2_handle_event(UINT16 event);

const tHCISU_IF hcisu_h2 = {
    hcisu_h2_init, hcisu_h2_open, hcisu_h2_close, hcisu_h2_send, hcisu_h2_handle_event,
};

static void hcisu_h2_usb_cback(int event, INT8 status) {
    if (event == UUSB_CLOSE_EVT) {
        bta_usb_close_evt(status);
    }
}

static UINT16 hcisu_h2_receive_msg(UINT16 port, tHCISU_H2_CB* p_cb) {
    UINT16 bytes_read = 0;
    UINT16 len;
    UINT8 byte;
    BOOLEAN msg_received;
    UINT16 usb_port;

    if (p_cb->state != HCISU_H2_OPENED) {
        return 0;
    }

    usb_port = port + 1;

    while (TRUE) {
        if (UUSB_Read(usb_port, &byte, 1) == 0) {
            break;
        }

        bytes_read++;
        msg_received = FALSE;

        switch (p_cb->rcv_state[port]) {
        case HCISU_H2_MSGTYPE_ST:
            if (usb_port == UUSB_CH_INTR) {
                p_cb->p_rcv_msg[port] = (BT_HDR*)GKI_getpoolbuf(HCI_CMD_POOL_ID);
                p_cb->rcv_msg_type[port] = HCISU_MSG_EVT;
            } else if (usb_port == UUSB_CH_BULK) {
                p_cb->p_rcv_msg[port] = (BT_HDR*)GKI_getpoolbuf(HCI_ACL_POOL_ID);
                p_cb->rcv_msg_type[port] = HCISU_MSG_ACL;
            } else if (usb_port == UUSB_CH_ISOC) {
                p_cb->p_rcv_msg[port] = (BT_HDR*)GKI_getpoolbuf(GKI_POOL_ID_1);
                p_cb->rcv_msg_type[port] = HCISU_MSG_SCO;
            } else {
                break;
            }

            if (p_cb->p_rcv_msg[port] != NULL) {
                p_cb->p_rcv_msg[port]->len = 0;
                p_cb->p_rcv_msg[port]->event = hcisu_msg_evt_table[p_cb->rcv_msg_type[port] - 1];
                p_cb->p_rcv_msg[port]->offset = 0;
                p_cb->rcv_state[port] = HCISU_H2_LEN_ST;
            } else {
                BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_ERROR, "HCIS: Unable to allocate buffer for incoming HCI message.");
                p_cb->rcv_state[port] = HCISU_H2_IGNORE_LEN_ST;
            }

            p_cb->rcv_len[port] = hcisu_preamble_table[p_cb->rcv_msg_type[port] - 1];
            /* fall through */

        case HCISU_H2_LEN_ST:
            *((UINT8*)(p_cb->p_rcv_msg[port] + 1) + p_cb->p_rcv_msg[port]->len++) = byte;
            p_cb->rcv_len[port]--;

            if (p_cb->rcv_len[port] == 0) {
                len = byte;

                if (p_cb->rcv_msg_type[port] == HCISU_MSG_ACL) {
                    len = (len << 8) + p_cb->prev_byte[port];

                    p_cb->p_rcv_msg[port] = l2cap_link_chk_pkt_start(p_cb->p_rcv_msg[port]);
                    if (p_cb->p_rcv_msg[port] == NULL) {
                        p_cb->rcv_len[port] = len;
                        if (len == 0) {
                            p_cb->rcv_state[port] = HCISU_H2_MSGTYPE_ST;
                        } else {
                            p_cb->rcv_state[port] = HCISU_H2_IGNORE_ST;
                        }
                        break;
                    }
                }

                p_cb->rcv_len[port] = len;

                if (len + hcisu_preamble_table[p_cb->rcv_msg_type[port] - 1] + BT_HDR_SIZE > GKI_get_buf_size(p_cb->p_rcv_msg[port])) {
                    GKI_freebuf(p_cb->p_rcv_msg[port]);
                    p_cb->p_rcv_msg[port] = NULL;
                    p_cb->rcv_state[port] = HCISU_H2_IGNORE_ST;
                    BT_TRACE_0(TRACE_LAYER_HCI, TRACE_TYPE_ERROR, "HCIS: Invalid length for incoming HCI message.");
                } else if (len != 0) {
                    p_cb->rcv_state[port] = HCISU_H2_DATA_ST;
                } else {
                    p_cb->rcv_state[port] = HCISU_H2_MSGTYPE_ST;
                    msg_received = TRUE;
                }
            } else {
                p_cb->prev_byte[port] = byte;
            }
            break;

        case HCISU_H2_IGNORE_LEN_ST:
            p_cb->rcv_len[port]--;

            if (p_cb->rcv_len[port] == 0) {
                len = byte;

                if (p_cb->rcv_msg_type[port] == HCISU_MSG_ACL) {
                    len = (len << 8) + p_cb->prev_byte[port];
                }

                p_cb->rcv_len[port] = len;
                p_cb->rcv_state[port] = HCISU_H2_IGNORE_ST;
            } else {
                p_cb->prev_byte[port] = byte;
            }
            break;

        case HCISU_H2_DATA_ST:
            *((UINT8*)(p_cb->p_rcv_msg[port] + 1) + p_cb->p_rcv_msg[port]->len++) = byte;
            p_cb->rcv_len[port]--;

            len = UUSB_Read(port + 1, (UINT8*)(p_cb->p_rcv_msg[port] + 1) + p_cb->p_rcv_msg[port]->len, p_cb->rcv_len[port]);
            bytes_read += len;
            p_cb->p_rcv_msg[port]->len += len;
            p_cb->rcv_len[port] -= len;

            if (p_cb->rcv_len[port] == 0) {
                if (p_cb->rcv_msg_type[port] == HCISU_MSG_ACL && !l2cap_link_chk_pkt_end()) {
                    p_cb->rcv_state[port] = HCISU_H2_MSGTYPE_ST;
                    break;
                }

                p_cb->rcv_state[port] = HCISU_H2_MSGTYPE_ST;
                msg_received = TRUE;
            }
            break;

        case HCISU_H2_IGNORE_ST:
            p_cb->rcv_len[port]--;

            if (p_cb->rcv_len[port] == 0) {
                p_cb->rcv_state[port] = HCISU_H2_MSGTYPE_ST;
            }
            break;
        }

        if (msg_received) {
            GKI_send_msg(hcisu_h2_cb.btu_task_id, BTU_HCI_RCV_MBOX, p_cb->p_rcv_msg[port]);
            p_cb->p_rcv_msg[port] = NULL;
        }
    }

    return bytes_read;
}

static void hcisu_h2_send_msg_now(tHCISU_H2_CB* p_cb, BT_HDR* p_msg) {
    UINT8* p = (UINT8*)(p_msg + 1) + p_msg->offset;
    UINT16 event = p_msg->event;
    UINT16 handle;
    UINT8 port;

    if (event == BT_EVT_TO_LM_HCI_ACL) {
        port = UUSB_CH_BULK;
    } else if (event == BT_EVT_TO_LM_HCI_SCO) {
        port = UUSB_CH_ISOC;
    } else if (event == BT_EVT_TO_LM_HCI_CMD) {
        port = UUSB_CH_CTRL;
    }

    /* Check if sending ACL data that needs fragmenting */
    if (event == BT_EVT_TO_LM_HCI_ACL && p_msg->len > btu_cb.hcit_acl_pkt_size) {
        /* Get the handle from the packet */
        handle = (UINT8)p[0] + ((UINT16)(p[1] << 8)); p += 2;

        /* Set packet boundary flags to "continuation packet" */
        handle = (handle & 0xCFFF) | 0x1000;

        /* Do all the first chunks */
        while (p_msg->len > btu_cb.hcit_acl_pkt_size) {
            UUSB_Write(port, p, btu_cb.hcit_acl_pkt_size, p_msg);

            /* Adjust offset and length for what we just sent */
            p_msg->offset += btu_cb.hcit_acl_data_size;
            p_msg->len -= btu_cb.hcit_acl_data_size;

            p = (UINT8*)(p_msg + 1) + p_msg->offset;

            UINT16_TO_STREAM(p, handle);

            if (p_msg->len > btu_cb.hcit_acl_pkt_size) {
                UINT16_TO_STREAM(p, btu_cb.hcit_acl_data_size);
            } else {
                UINT16_TO_STREAM(p, p_msg->len - HCI_DATA_PREAMBLE_SIZE);
            }

            /* If we were only to send partial buffer, stop when done. */
            /* Send the buffer back to L2CAP to send the rest of it later */
            if (p_msg->layer_specific) {
                if (--p_msg->layer_specific == 0) {
                    p_msg->event = BT_EVT_TO_BTU_L2C_SEG_XMIT;
                    GKI_send_msg(hcisu_h2_cb.btu_task_id, BTU_HCI_RCV_MBOX, p_msg);
                    return;
                }
            }
        }
    }

    UUSB_Write(port, p, p_msg->len, p_msg);
    GKI_freebuf(p_msg);
}

static void hcisu_h2_init(UINT8 btu_task_id, UINT8 hcisu_task_id, UINT16 port_events) {
    hcisu_h2_cb.state = HCISU_H2_CLOSED;
    hcisu_h2_cb.rcv_state[0] = HCISU_H2_MSGTYPE_ST;
    hcisu_h2_cb.rcv_state[1] = HCISU_H2_MSGTYPE_ST;
    hcisu_h2_cb.rcv_state[2] = HCISU_H2_MSGTYPE_ST;
    hcisu_h2_cb.btu_task_id = btu_task_id;
    hcisu_h2_cb.hcisu_task_id = hcisu_task_id;
    hcisu_h2_cb.port_events = port_events;
}

static BOOLEAN hcisu_h2_open(void* p_cfg) {
    tHCISU_H2_CFG* p_h2_cfg = (tHCISU_H2_CFG*)p_cfg;
    tUUSB_CFG cfg;

    cfg.unkB = 0;
    cfg.vid = p_h2_cfg->vid;
    cfg.pid = p_h2_cfg->pid;
    cfg.btu_task_id = hcisu_h2_cb.btu_task_id;

    hcisu_h2_cb.state = HCISU_H2_OPENED;

    UUSB_Register(&cfg);
    UUSB_Open(&cfg, hcisu_h2_usb_cback);

    return TRUE;
}

static void hcisu_h2_close(void) {
    hcisu_h2_cb.state = HCISU_H2_CLOSED;

    UUSB_Close();
    UUSB_Unregister();
}

static BOOLEAN hcisu_h2_send(BT_HDR* p_msg) {
    hcisu_h2_send_msg_now(&hcisu_h2_cb, p_msg);
    return TRUE;
}

static UINT32 hcisu_h2_handle_event(UINT16 event) {
    hcisu_h2_receive_msg(event - 8 - hcisu_h2_cb.port_events, &hcisu_h2_cb);
    return 0;
}

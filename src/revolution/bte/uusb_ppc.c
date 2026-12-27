#include <revolution/ipc.h>
#include <revolution/os.h>
#include <revolution/usb.h>

#include "bt_target.h"

#include "gki.h"
#include "hcisu.h"
#include "l2c_int.h"
#include "uusb.h"

#include <cstring>

/* Device ids of the Bluetooth module */
#define UUSB_VID 0x057E
#define UUSB_PID 0x0305

/* Writes that can be on their way at the same time, for each endpoint */
#define UUSB_MAX_WRITES 5

/* States of the driver */
#define UUSB_CLOSED_ST 0
#define UUSB_OPENED_ST 2
#define UUSB_REGISTERED_ST 4
#define UUSB_UNREGISTERED_ST 5

#define ROUND_UP_32(p) (((u32)(p) + 31) & ~31)

typedef struct {
    IOSFd fd;
    UINT32 unk4;
    UINT32 unk8;
    UINT32 unkC;
    UINT8 bulk_out_ep;
    UINT8 bulk_in_ep;
    UINT8 intr_in_ep;
    UINT8 isoc_ep;
    UINT32 vid;
    UINT32 pid;
    UINT8 intr_pool_id;
    UINT8 bulk_pool_id;
    tUUSB_CBACK* p_cback;
    tUUSB_CFG* p_cfg;
    UINT8 registered;
    UINT8 state;
    UINT8 unk2A;
    UINT8 intr_pending;
    BUFFER_Q bulk_q;
    UINT8 bulk_writes;
    BUFFER_Q ctrl_q;
    UINT8 ctrl_writes;
} tUUSB;

static tUUSB usb __attribute__((aligned(32)));
static u8 __uusb_ppc_stack1[0x1000] __attribute__((aligned(32)));
static u8 __uusb_ppc_stack2[0x1000] __attribute__((aligned(32)));

volatile BOOL wait4hci = TRUE;
IOSFd __ntd_ios_file_descriptor = -1;
u32 __ntd_pid;
u32 __ntd_vid;
static u8 __ntd_vid_pid_specified;
u32 __ntd_ohci_init_flag;
u32 __ntd_ohci;
static UINT8 uusb_registered;
static UINT8 uusb_opened;

static void uusb_ReadIntrDataCB(IOSError result, void* p_arg);
static void uusb_ReadBulkDataCB(IOSError result, void* p_arg);
static void uusb_WriteCtrlDataCB(IOSError result, void* p_arg);
static void uusb_WriteBulkDataCB(IOSError result, void* p_arg);

static void uusb_CloseDeviceCB(IOSError result, void* p_arg) {
    usb.fd = 0;
    usb.bulk_out_ep = 0;
    usb.bulk_in_ep = 0;
    usb.intr_in_ep = 0;
    usb.isoc_ep = 0;
    uusb_opened = FALSE;

    IUSB_CloseLib();

    GKI_disable();
    usb.state = UUSB_UNREGISTERED_ST;
    usb.registered = FALSE;
    uusb_registered = FALSE;
    GKI_enable();

    if (usb.p_cback) {
        usb.p_cback(UUSB_CLOSE_EVT, result);
    }
}

/* Asks for the next event. The data has to be aligned to 32 bytes inside of the buffer. */
static inline void uusb_IssueIntrRead(void) {
    BT_HDR* p_buf;
    u8* p_data;

    while (!(p_buf = (BT_HDR*)GKI_getpoolbuf(usb.intr_pool_id))) {
    }

    p_buf->event = BT_EVT_TO_BTU_HCI_EVT;
    p_buf->len = 0;
    p_data = (u8*)ROUND_UP_32(p_buf + 1);
    p_buf->offset = p_data - (u8*)(p_buf + 1);

    if (IUSB_ReadIntrMsgAsync(usb.fd, usb.intr_in_ep, GKI_get_buf_size(p_buf) - 40 - p_buf->offset, (char*)p_data, uusb_ReadIntrDataCB, p_buf) != IOS_ERROR_OK) {
        GKI_freebuf(p_buf);
    }

    usb.intr_pending = TRUE;
}

static inline void uusb_IssueBulkRead(void) {
    BT_HDR* p_buf;
    u8* p_data;

    while (!(p_buf = (BT_HDR*)GKI_getpoolbuf(usb.bulk_pool_id))) {
    }

    p_buf->event = BT_EVT_TO_BTU_HCI_ACL;
    p_buf->len = 0;
    p_data = (u8*)ROUND_UP_32(p_buf + 1);
    p_buf->offset = p_data - (u8*)(p_buf + 1);

    if (IUSB_ReadBlkMsgAsync(usb.fd, usb.bulk_in_ep, GKI_get_buf_size(p_buf) - 40 - p_buf->offset, (char*)p_data, uusb_ReadBulkDataCB, p_buf) != IOS_ERROR_OK) {
        GKI_freebuf(p_buf);
    }
}

static void uusb_ReadIntrDataCB(IOSError result, void* p_arg) {
    BT_HDR* p_msg;
    void* p_none;
    BT_HDR* p_buf = (BT_HDR*)p_arg;

    usb.intr_pending = FALSE;

    if (usb.state != UUSB_OPENED_ST) {
        GKI_freebuf(p_buf);
        GKI_delete_pool(usb.intr_pool_id);
        usb.intr_pool_id = GKI_INVALID_POOL;
        return;
    }

    p_none = NULL;
    if (p_buf != p_none) {
        if (result <= 0) {
            GKI_freebuf(p_buf);
        } else {
            p_msg = (BT_HDR*)GKI_getpoolbuf(HCI_CMD_POOL_ID);

            if (!p_msg) {
                GKI_freebuf(p_buf);
            } else {
                p_buf->event = BT_EVT_TO_BTU_HCI_EVT;
                p_buf->len = result;
                memcpy(p_msg, p_buf, (((UINT16)result + p_buf->offset + sizeof(BT_HDR)) & ~3) + 4);

                OSSwitchFiberEx((u32)p_msg, 0, 0, 0, (u32)bta_ci_hci_msg_handler, (u32)(__uusb_ppc_stack1 + sizeof(__uusb_ppc_stack1)));
                GKI_freebuf(p_buf);
            }
        }
    }

    uusb_IssueIntrRead();
}

static void uusb_ReadBulkDataCB(IOSError result, void* p_arg) {
    BT_HDR* p_msg;
    BT_HDR* p_buf = (BT_HDR*)p_arg;

    if (usb.state != UUSB_OPENED_ST) {
        GKI_freebuf(p_buf);
        GKI_delete_pool(usb.bulk_pool_id);
        usb.bulk_pool_id = GKI_INVALID_POOL;
        return;
    }

    if (result <= 0) {
        GKI_freebuf(p_buf);
    } else {
        p_buf->len = result;
        p_msg = (BT_HDR*)GKI_getpoolbuf(HCI_ACL_POOL_ID);

        if (!p_msg) {
            GKI_freebuf(p_buf);
        } else {
            memcpy(p_msg, p_buf, ((p_buf->len + p_buf->offset + sizeof(BT_HDR)) & ~3) + 4);

            p_msg = l2cap_link_chk_pkt_start(p_msg);
            if (p_msg != NULL && l2cap_link_chk_pkt_end()) {
                OSSwitchFiberEx((u32)p_msg, 0, 0, 0, (u32)bta_ci_hci_msg_handler, (u32)(__uusb_ppc_stack2 + sizeof(__uusb_ppc_stack2)));
            }
            GKI_freebuf(p_buf);
        }
    }

    uusb_IssueBulkRead();
}

static void uusb_WriteCtrlDataCB(IOSError result, void* p_arg) {
    BT_HDR* p_buf;

    if (p_arg) {
        GKI_freebuf(p_arg);

        GKI_disable();
        usb.ctrl_writes--;
        GKI_enable();
    }

    if (usb.ctrl_writes < UUSB_MAX_WRITES && usb.ctrl_q.count != 0) {
        p_buf = (BT_HDR*)GKI_dequeue(&usb.ctrl_q);

        if (IUSB_WriteCtrlMsgAsync(usb.fd, 0x20, 0, 0, 0, p_buf->len, (char*)(p_buf + 1) + p_buf->offset, uusb_WriteCtrlDataCB, p_buf) < 0) {
            GKI_enqueue_head(&usb.ctrl_q, p_buf);
        } else {
            GKI_disable();
            usb.ctrl_writes++;
            GKI_enable();
        }
    }
}

static void uusb_WriteBulkDataCB(IOSError result, void* p_arg) {
    BT_HDR* p_buf;

    if (p_arg) {
        GKI_freebuf(p_arg);

        GKI_disable();
        usb.bulk_writes--;
        GKI_enable();
    }

    if (usb.bulk_writes < UUSB_MAX_WRITES && usb.bulk_q.count != 0) {
        p_buf = (BT_HDR*)GKI_dequeue(&usb.bulk_q);

        if (IUSB_WriteBlkMsgAsync(usb.fd, usb.bulk_out_ep, p_buf->len, (char*)(p_buf + 1) + p_buf->offset, uusb_WriteBulkDataCB, p_buf) < 0) {
            GKI_enqueue_head(&usb.bulk_q, p_buf);
        } else {
            GKI_disable();
            usb.bulk_writes++;
            GKI_enable();
        }
    }
}

static inline IOSError uusb_OpenDevice(UINT32 vid, UINT32 pid) {
    IOSError result;

    if (__ntd_ohci_init_flag == TRUE) {
        u32 ohci = __ntd_ohci;

        if (ohci == 0) {
            result = IUSB_OpenDeviceIds("oh0", vid, pid, &usb.fd);
        } else if (ohci == 1) {
            result = IUSB_OpenDeviceIds("oh1", vid, pid, &usb.fd);
        }
    } else {
        result = IUSB_OpenDeviceIds("oh1", vid, pid, &usb.fd);
    }

    return result;
}

void UUSB_Register(tUUSB_CFG* p_cfg) {
    IOSError result;

    memset(&usb, 0, sizeof(usb));

    GKI_disable();
    usb.state = UUSB_UNREGISTERED_ST;
    GKI_enable();

    if (!uusb_registered) {
        usb.registered = FALSE;
        uusb_registered = TRUE;
    }

    if (IPCCltInit() != IOS_ERROR_OK) {
        return;
    }

    if (IUSB_OpenLib() != IOS_ERROR_OK) {
        return;
    }

    usb.p_cfg = p_cfg;

    if (__ntd_vid_pid_specified == TRUE) {
        usb.vid = __ntd_vid;
        usb.pid = __ntd_pid;
    } else {
        usb.vid = UUSB_VID;
        usb.pid = UUSB_PID;
    }

    usb.bulk_out_ep = 0;
    usb.bulk_in_ep = 0;
    usb.intr_in_ep = 0;
    usb.isoc_ep = 0;

    result = uusb_OpenDevice(usb.vid, usb.pid);

    if (result >= 0) {
        __ntd_ios_file_descriptor = result;
    }

    if (result < 0) {
        return;
    }

    usb.bulk_out_ep = 0x02;
    usb.bulk_in_ep = 0x82;
    usb.intr_in_ep = 0x81;
    usb.isoc_ep = 0;

    GKI_init_q(&usb.bulk_q);
    usb.bulk_writes = 0;
    GKI_init_q(&usb.ctrl_q);
    usb.ctrl_writes = 0;

    usb.intr_pool_id = GKI_create_pool(660, 45, GKI_RESTRICTED_POOL, NULL);
    usb.bulk_pool_id = GKI_create_pool(1800, 30, GKI_RESTRICTED_POOL, NULL);

    if (usb.intr_pool_id == GKI_INVALID_POOL || usb.bulk_pool_id == GKI_INVALID_POOL) {
        return;
    }

    GKI_disable();
    usb.state = UUSB_REGISTERED_ST;
    GKI_enable();

    wait4hci = TRUE;
}

void UUSB_Open(tUUSB_CFG* p_cfg, tUUSB_CBACK* p_cback) {
    if (usb.state != UUSB_REGISTERED_ST) {
        return;
    }

    if (usb.intr_pool_id == GKI_INVALID_POOL || usb.bulk_pool_id == GKI_INVALID_POOL) {
        return;
    }

    GKI_disable();
    usb.p_cback = p_cback;
    usb.state = UUSB_OPENED_ST;
    GKI_enable();

    uusb_IssueIntrRead();
    uusb_IssueBulkRead();

    wait4hci = FALSE;
}

/* The callbacks hand the received data to the stack themselves */
UINT16 UUSB_Read(UINT8 port, UINT8* p_data, UINT16 len) {
    return 0;
}

UINT16 UUSB_Write(int port, UINT8* p_data, UINT16 len, BT_HDR* p_msg) {
    IOSError result = IOS_ERROR_OK;
    BT_HDR* p_buf;
    u8* p_dst;
    u8* p_cmd_data;
    BT_HDR* p_cmd;

    if (usb.state != UUSB_OPENED_ST) {
        return 0;
    }

    if (port == UUSB_CH_CTRL) {
        goto write_ctrl;
    }
    if (port == UUSB_CH_BULK) {
        goto write_bulk;
    }
    goto end;

write_ctrl: {
        p_cmd = (BT_HDR*)GKI_getpoolbuf(usb.intr_pool_id);
        if (!p_cmd) {
            return 0;
        }

        p_cmd->len = len;
        p_cmd_data = (u8*)ROUND_UP_32(p_cmd + 1);
        p_cmd->offset = p_cmd_data - (u8*)(p_cmd + 1);
        memcpy(p_cmd_data, p_data, len);

        if (usb.ctrl_writes < UUSB_MAX_WRITES && usb.ctrl_q.count == 0) {
            result = IUSB_WriteCtrlMsgAsync(usb.fd, 0x20, 0, 0, 0, len, (char*)p_cmd_data, uusb_WriteCtrlDataCB, p_cmd);
        } else {
            GKI_enqueue(&usb.ctrl_q, p_cmd);
            return 0;
        }

        if (result != IOS_ERROR_OK) {
            GKI_freebuf(p_cmd);
        } else {
            GKI_disable();
            usb.ctrl_writes++;
            GKI_enable();
        }
        goto end;
    }

write_bulk: {
        p_buf = (BT_HDR*)GKI_getpoolbuf(usb.bulk_pool_id);
        if (!p_buf) {
            return 0;
        }

        p_buf->len = len;
        p_dst = (u8*)ROUND_UP_32(p_buf + 1);
        p_buf->offset = p_dst - (u8*)(p_buf + 1);
        memcpy(p_dst, p_data, len);

        if (usb.bulk_writes < UUSB_MAX_WRITES && usb.bulk_q.count == 0) {
            result = IUSB_WriteBlkMsgAsync(usb.fd, usb.bulk_out_ep, len, (char*)p_dst, uusb_WriteBulkDataCB, p_buf);
        } else {
            GKI_enqueue(&usb.bulk_q, p_buf);
            return 0;
        }

        if (result != IOS_ERROR_OK) {
            GKI_freebuf(p_buf);
        } else {
            GKI_disable();
            usb.bulk_writes++;
            GKI_enable();
        }
    }

end:
    return result;
}

void UUSB_Close(void) {
    GKI_disable();
    usb.state = UUSB_CLOSED_ST;
    GKI_enable();

    if (usb.bulk_q.count != 0) {
        while (usb.bulk_q.count != 0) {
            GKI_freebuf(GKI_dequeue(&usb.bulk_q));
        }
    }

    if (usb.ctrl_q.count != 0) {
        while (usb.ctrl_q.count != 0) {
            GKI_freebuf(GKI_dequeue(&usb.ctrl_q));
        }
    }

    IUSB_CloseDeviceAsync(usb.fd, uusb_CloseDeviceCB, NULL);
}

void UUSB_Unregister(void) {
    IUSB_CloseLib();

    GKI_disable();
    usb.state = UUSB_UNREGISTERED_ST;
    usb.registered = FALSE;
    uusb_registered = FALSE;
    GKI_enable();
}

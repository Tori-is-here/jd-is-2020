#ifndef HCISU_H
#define HCISU_H

#include "bt_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Functions of an HCI transport */
typedef struct {
    void (*init)(UINT8 btu_task_id, UINT8 hcisu_task_id, UINT16 port_events);
    BOOLEAN (*open)(void* p_cfg);
    void (*close)(void);
    BOOLEAN (*send)(BT_HDR* p_msg);
    UINT32 (*handle_event)(UINT16 event);
} tHCISU_IF;

/* Settings of the USB transport */
typedef struct {
    UINT16 vid;
    UINT16 pid;
} tHCISU_H2_CFG;

extern const tHCISU_IF hcisu_h2;
extern const tHCISU_IF* p_hcisu_if;
extern void* p_hcisu_cfg;

void bte_hcisu_send(BT_HDR* p_msg, UINT16 event);
void bte_hcisu_task(UINT32 params);
void bte_hcisu_close(void);
void bta_ci_hci_msg_handler(void* p_msg);

void bta_usb_close_evt(INT8 status);

#ifdef __cplusplus
}
#endif

#endif

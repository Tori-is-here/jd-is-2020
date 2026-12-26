/**
 * msg.c
 * Description:
 */

#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msg.h"
#include "trk.h"

static u16 TRK_sequence;

DSError TRKMessageSend(TRKBuffer* msg) {
    int error;

    if (TRK_sequence == 0) {
        TRK_sequence = 1;
    }

    *(u16*)&msg->data[6] = TRK_sequence++;

    error = TRKWriteUARTN(msg->data, msg->length);
    if (error != UART_NoError) {
        OSReport("MetroTRK - TRK_WriteUARTN returned %ld\n", error);
    }

    return DS_NoError;
}

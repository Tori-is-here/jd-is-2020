#include "__wpad.h"

void WPADiClearMemBlock(s32 chan) {
    WPADControlBlock* p_wpd = _wpdcb[chan];

    p_wpd->memBlock.busy = FALSE;
    p_wpd->memBlock.data = NULL;
    p_wpd->memBlock.len = 0;
    p_wpd->memBlock.addr = 0;
    p_wpd->memBlock.cb = NULL;
}

s32 WPADWriteExtReg(s32 chan, const void* p_buf, u16 len, u8 type, u16 addr, WPADCallback callback) {
    WPADControlBlock* p_wpd = _wpdcb[chan];
    BOOL enable;
    BOOL setup;
    s32 status;
    u32 reg;

    enable = OSDisableInterrupts();
    status = p_wpd->status;
    setup = p_wpd->handshakeFinished;
    OSRestoreInterrupts(enable);

    if (status != WPAD_ERR_NO_CONTROLLER) {
        if (!setup) {
            status = WPAD_ERR_BUSY;
        } else {
            reg = (type << 16) | addr;
            reg |= 0x04000000;
            status = WPADiSendWriteData(&p_wpd->stdCmdQueue, (void*)p_buf, len, reg, callback)
                         ? WPAD_CESUCCESS
                         : WPAD_CEBUSY;
        }
    }

    if (status != WPAD_ERR_OK && callback) {
        callback(chan, status);
    }

    return status;
}

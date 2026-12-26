#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msghndlr.h"
#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/nubevent.h"
#include "trk.h"
#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/mem_TRK.h"
#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msgbuf.h"
#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msg.h"
#include <revolution/os.h>

static BOOL IsTRKConnected;
static u32 gTRKReplySequence;

static inline DSError TRKSendReply(int replyError) {
    CommandReply reply;

    TRK_memset(&reply, 0, sizeof(CommandReply));
    reply.commandID.b = DSMSG_ReplyACK;
    gTRKReplySequence++;
    reply._00 = sizeof(CommandReply);
    reply.replyError.b = replyError;
    reply._0C = gTRKReplySequence++;
    TRKWriteUARTN(&reply, sizeof(CommandReply));
    return DS_NoError;
}

BOOL GetTRKConnected(void) {
    return IsTRKConnected;
}

DSError TRKDoConnect(TRKBuffer* buffer) {
    IsTRKConnected = TRUE;
    return TRKSendReply(DSREPLY_NoError);
}

DSError TRKDoDisconnect(TRKBuffer* buffer) {
    TRKEvent event;

    IsTRKConnected = FALSE;
    TRKSendReply(DSREPLY_NoError);
    TRKConstructEvent(&event, 1);
    TRKPostEvent(&event);
    return DS_NoError;
}

DSError TRKDoReset(TRKBuffer* buffer) {
    TRKSendReply(DSREPLY_NoError);
    __TRK_reset();
    return DS_NoError;
}

DSError TRKDoOverride(TRKBuffer* buffer) {
    TRKSendReply(DSREPLY_NoError);
    __TRK_copy_vectors();
    return DS_NoError;
}

DSError TRKDoReadMemory(TRKBuffer* buffer) {
    u8 buf[0x820] ATTRIBUTE_ALIGN(32);
    size_t tempLength;
    int result = DS_NoError;
    int replyErr;
    int options;
    size_t length;
    u32 start;

    options = buffer->data[8];
    start = *(u32*)(buffer->data + 16);
    length = *(u16*)(buffer->data + 12);

    if (options & DSMSGMEMORY_Extended) {
        return TRKSendReply(DSREPLY_UnsupportedOptionError);
    }

    if (result == DS_NoError) {
        tempLength = length;
        result = TRKTargetAccessMemory(buf, start, &tempLength,
                                       options & DSMSGMEMORY_Userview ? 0 : 1, TRUE);
        TRKResetBuffer(buffer, 0);

        if (result == DS_NoError) {
            CommandReply reply;
            TRK_memset(&reply, 0, sizeof(CommandReply));
            reply.replyError.b = result;
            reply._00 = tempLength + 0x40;
            reply.commandID.b = DSMSG_ReplyACK;
            reply._0C = gTRKReplySequence++;
            TRKAppendBuffer(buffer, &reply, sizeof(CommandReply));

            if (options & 0x40) {
                result = TRKAppendBuffer(buffer, buf + (start & 0x1F), tempLength);
            } else {
                result = TRKAppendBuffer(buffer, buf, tempLength);
            }
        }
    }

    if (result) {
        switch (result) {
        case DS_CWDSException:
            replyErr = DSREPLY_CWDSException;
            break;
        case DS_InvalidMemory:
            replyErr = DSREPLY_InvalidMemoryRange;
            break;
        case DS_InvalidProcessID:
            replyErr = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyErr = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyErr = DSREPLY_OSError;
            break;
        default:
            replyErr = DSREPLY_CWDSError;
            break;
        }
        return TRKSendReply(replyErr);
    }

    return TRKMessageSend(buffer);
}

DSError TRKDoWriteMemory(TRKBuffer* b) {
    u8 buf[0x820] ATTRIBUTE_ALIGN(32);
    size_t tempLength;
    int result = DS_NoError;
    int replyErr;
    int options;
    size_t length;
    u32 start;

    options = b->data[8];
    start = *(u32*)(b->data + 16);
    length = *(u16*)(b->data + 12);

    if (options & DSMSGMEMORY_Extended) {
        return TRKSendReply(DSREPLY_UnsupportedOptionError);
    }

    if (result == DS_NoError) {
        tempLength = length;
        TRKSetBufferPosition(b, 0x40);
        TRKReadBuffer(b, buf, tempLength);
        result = TRKTargetAccessMemory(buf, start, &tempLength,
                                       options & DSMSGMEMORY_Userview ? 0 : 1, FALSE);
        TRKResetBuffer(b, 0);

        if (result == DS_NoError) {
            CommandReply reply;
            TRK_memset(&reply, 0, sizeof(CommandReply));
            reply._00 = 0x40;
            reply.commandID.b = DSMSG_ReplyACK;
            reply.replyError.b = result;
            reply._0C = gTRKReplySequence++;
            result = TRKAppendBuffer(b, &reply, sizeof(CommandReply));
        }
    }

    if (result != DS_NoError) {
        switch (result) {
        case DS_CWDSException:
            replyErr = DSREPLY_CWDSException;
            break;
        case DS_InvalidMemory:
            replyErr = DSREPLY_InvalidMemoryRange;
            break;
        case DS_InvalidProcessID:
            replyErr = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyErr = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyErr = DSREPLY_OSError;
            break;
        default:
            replyErr = DSREPLY_CWDSError;
            break;
        }
        return TRKSendReply(replyErr);
    }

    return TRKMessageSend(b);
}

DSError TRKDoReadRegisters(TRKBuffer* b) {
    int error;
    u16 firstRegister;
    u16 lastRegister;
    size_t registersLength;
    CommandReply local_50;

    firstRegister = *(u16*)(b->data + 12);
    lastRegister = *(u16*)(b->data + 16);

    if (firstRegister > lastRegister) {
        return TRKSendReply(DSREPLY_InvalidRegisterRange);
    }

    local_50.commandID.b = DSMSG_ReplyACK;
    local_50._00 = 0x468;
    local_50._0C = gTRKReplySequence++;

    TRKResetBuffer(b, 0);

    TRKAppendBuffer_ui8(b, (u8*)&local_50, sizeof(CommandReply));

    error = TRKTargetAccessDefault(0, 36, b, &registersLength, TRUE);

    if (error == DS_NoError) {
        error = TRKTargetAccessFP(0, 33, b, &registersLength, TRUE);
    }
    if (error == DS_NoError) {
        error = TRKTargetAccessExtended1(0, 0x60, b, &registersLength, TRUE);
    }
    if (error == DS_NoError) {
        error = TRKTargetAccessExtended2(0, 31, b, &registersLength, TRUE);
    }

    // Check if there was an error, and respond accordingly
    if (error != DS_NoError) {
        int replyError;
        switch (error) {
        case DS_UnsupportedError:
            replyError = DSREPLY_UnsupportedOptionError;
            break;
        case DS_InvalidRegister:
            replyError = DSREPLY_InvalidRegisterRange;
            break;
        case DS_CWDSException:
            replyError = DSREPLY_CWDSException;
            break;
        case DS_InvalidProcessID:
            replyError = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyError = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyError = DSREPLY_OSError;
            break;
        default:
            replyError = DSREPLY_CWDSError;
        }

        return TRKSendReply(replyError);
    } else {
        // No error, send ack
        return TRKMessageSend(b);
    }
}

DSError TRKDoWriteRegisters(TRKBuffer* b) {
    int error;
    int replyError;
    u8 options;
    u16 firstRegister;
    u16 lastRegister;
    size_t registersLength;

    options = b->data[8];
    firstRegister = *(u16*)(b->data + 12);
    lastRegister = *(u16*)(b->data + 16);

    TRKSetBufferPosition(b, 0);

    if (firstRegister > lastRegister) {
        return TRKSendReply(DSREPLY_InvalidRegisterRange);
    }

    TRKSetBufferPosition(b, 0x40);

    switch (options) {
    case DSREG_Default:
        error = TRKTargetAccessDefault(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case DSREG_FP:
        error = TRKTargetAccessFP(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case DSREG_Extended1:
        error = TRKTargetAccessExtended1(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    case DSREG_Extended2:
        error = TRKTargetAccessExtended2(firstRegister, lastRegister, b, &registersLength, FALSE);
        break;
    default:
        // invalid option
        error = DS_UnsupportedError;
        break;
    }

    TRKResetBuffer(b, 0);

    if (error == DS_NoError) {
        CommandReply local_50;
        TRK_memset(&local_50, 0, sizeof(CommandReply));
        local_50._00 = 0x40;
        local_50.commandID.b = DSMSG_ReplyACK;
        local_50.replyError.b = error;
        local_50._0C = gTRKReplySequence++;
        error = TRKAppendBuffer(b, (u8*)&local_50, sizeof(CommandReply));
    }

    // Check if there was an error, and respond accordingly
    if (error != DS_NoError) {
        switch (error) {
        case DS_UnsupportedError:
            replyError = DSREPLY_UnsupportedOptionError;
            break;
        case DS_InvalidRegister:
            replyError = DSREPLY_InvalidRegisterRange;
            break;
        case DS_MessageBufferReadError:
            replyError = DSREPLY_PacketSizeError;
            break;
        case DS_CWDSException:
            replyError = DSREPLY_CWDSException;
            break;
        case DS_InvalidProcessID:
            replyError = DSREPLY_InvalidProcessID;
            break;
        case DS_InvalidThreadID:
            replyError = DSREPLY_InvalidThreadID;
            break;
        case DS_OSError:
            replyError = DSREPLY_OSError;
            break;
        default:
            replyError = DSREPLY_CWDSError;
        }

        return TRKSendReply(replyError);
    } else {
        // No error, send ack
        return TRKMessageSend(b);
    }
}

DSError TRKDoContinue(TRKBuffer*) {
    if (!TRKTargetStopped()) {
        return TRKSendReply(DSREPLY_NotStopped);
    }

    TRKSendReply(DSREPLY_NoError);
    return TRKTargetContinue();
}

DSError TRKDoStep(TRKBuffer* b) {
    DSError result;
    u8 options;
    u8 count;
    u32 rangeStart;
    u32 rangeEnd;
    u32 pc;
    TRKSetBufferPosition(b, 0);

    options = *(u8*)&b->data[8];
    rangeStart = *(u32*)&b->data[16];
    rangeEnd = *(u32*)&b->data[20];

    switch (options) {
    case DSSTEP_IntoCount:
    case DSSTEP_OverCount:
        count = b->data[12];
        if (count >= 1) {
            break;
        }
        return TRKSendReply(DSREPLY_ParameterError);
    case DSSTEP_IntoRange:
    case DSSTEP_OverRange:
        pc = TRKTargetGetPC();
        if (pc >= rangeStart && pc <= rangeEnd) {
            break;
        }
        return TRKSendReply(DSREPLY_ParameterError);
    default:
        return TRKSendReply(DSREPLY_UnsupportedOptionError);
    }

    if (!TRKTargetStopped()) {
        return TRKSendReply(DSREPLY_NotStopped);
    } else {
        result = TRKSendReply(DSREPLY_NoError);
        switch (options) {
        case DSSTEP_IntoCount:
        case DSSTEP_OverCount:
            result = TRKTargetSingleStep(count, (options == DSSTEP_OverCount));
            break;
        case DSSTEP_IntoRange:
        case DSSTEP_OverRange:
            result = TRKTargetStepOutOfRange(rangeStart, rangeEnd, (options == DSSTEP_OverRange));
            break;
        }

        return result;
    }
}

DSError TRKDoStop(TRKBuffer* b) {
    MessageCommandID c;

    switch (TRKTargetStop()) {
    case DS_NoError:
        c = DSMSG_Ping;
        break;
    case DS_InvalidProcessID:
        c = '!';
        break;
    case DS_InvalidThreadID:
        c = '\"';
        break;
    case DS_OSError:
        c = ' ';
        break;
    default:
        c = DSMSG_Connect;
        break;
    }

    TRKSendReply(c);

    return DS_NoError;
}

DSError TRKDoSetOption(TRKBuffer* message) {
    u8 enable = message->data[0xc];

    if (message->data[0x8] == '\1') {
        OSReport("\nMetroTRK Option : SerialIO - ");
        if (enable) {
            OSReport("Enable\n");
        } else {
            OSReport("Disable\n");
        }
        SetUseSerialIO(enable);
    }

    TRKSendReply(DS_NoError);

    return 0;
}

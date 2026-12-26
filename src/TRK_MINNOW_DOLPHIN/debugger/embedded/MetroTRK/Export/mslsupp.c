#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msghndlr.h"
#include "TRK_MINNOW_DOLPHIN/Os/dolphin/target_options.h"
#include "TRK_MINNOW_DOLPHIN/ppc/Export/targsupp.h"

typedef struct FileModes {
    u32 open_mode : 2;
    u32 io_mode : 3;
    u32 buffer_mode : 2;
    u32 file_kind : 3;
    u32 file_orientation : 2;
    u32 binary_io : 1;
} FileModes;

DSIOResult __read_file(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __write_file(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __close_file(u32 handle);
DSIOResult __access_file(u32 handle, u8* buffer, size_t* count, void* ref_con, MessageCommandID cmd);
u8 convertFileMode(FileModes* mode);

// The original keeps every function in this file separate.
#pragma dont_inline on

DSIOResult __access_file(u32 handle, u8* buffer, size_t* count, void* ref_con, MessageCommandID cmd) {
    size_t countTemp;
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    countTemp = *count;
    r0 = TRKAccessFile(cmd, handle, &countTemp, buffer);
    *count = countTemp;

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

u8 convertFileMode(FileModes* mode) {
    u8 result = 0;
    int open_mode = mode->open_mode;
    int io_mode = mode->io_mode;
    u32 binary = mode->binary_io;

    switch (open_mode) {
    case 0:
        result |= 1;
        break;
    case 2:
        result |= 2;
        break;
    case 1:
        result |= 4;
        break;
    }

    switch (io_mode) {
    case 1:
        result |= 1;
        break;
    case 2:
        result |= 2;
        break;
    case 6:
        result |= 4;
        break;
    case 3:
        result |= 0x12;
        break;
    case 7:
        result |= 7;
        break;
    }

    if (binary == 1) {
        result |= 8;
    }

    return result;
}

DSIOResult __position_file(u32 handle, u32* position, int mode, void* ref_con) {
    int origin = 0;
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    if (mode == 0) {
        origin = 0;
    } else if (mode == 1) {
        origin = 1;
    } else if (mode == 2) {
        origin = 2;
    }

    r0 = TRKPositionFile(DSMSG_PositionFile, handle, position, (u8*)origin);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

DSIOResult __close_file(u32 handle) {
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    r0 = TRKCloseFile(DSMSG_CloseFile, handle);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

DSIOResult __open_file(const char* name, FileModes* mode, u32* handle) {
    u32 r0;
    u8 fileMode;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    fileMode = convertFileMode(mode);
    r0 = TRKOpenFile(DSMSG_OpenFile, (u32)name, (u32*)fileMode, (u8*)handle);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

DSIOResult __write_file(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    return __access_file(handle, buffer, count, ref_con, DSMSG_WriteFile);
}

DSIOResult __read_file(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    return __access_file(handle, buffer, count, ref_con, DSMSG_ReadFile);
}

DSIOResult __close_console(u32 handle) {
    return __close_file(handle);
}

DSIOResult __TRK_write_console(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    if (GetUseSerialIO() == 0) {
        return DS_IOError;
    }
    return __write_file(DS_Stdout, buffer, count, ref_con);
}

DSIOResult __read_console(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    if (GetUseSerialIO() == 0) {
        return DS_IOError;
    }
    return __read_file(DS_Stdin, buffer, count, ref_con);
}

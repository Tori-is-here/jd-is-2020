#include <revolution/os.h>

#include "bt_target.h"

#include <cstdarg>
#include <cstdio>

/* Set to drop all trace messages */
extern BOOLEAN bte_log_disabled;

void LogMsg(UINT32 trace_set_mask, const char* fmt_str, ...) {
    static char buffer[2000];
    va_list ap;

    va_start(ap, fmt_str);
    vsprintf(buffer, fmt_str, ap);
    va_end(ap);

    sprintf(buffer, "%s\n", buffer);
    OSReport(buffer);
}

void LogMsg_0(UINT32 trace_set_mask, const char* p_str) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, p_str);
    }
}

void LogMsg_1(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1);
    }
}

void LogMsg_2(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1, UINT32 p2) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1, p2);
    }
}

void LogMsg_3(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1, UINT32 p2, UINT32 p3) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1, p2, p3);
    }
}

void LogMsg_4(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1, UINT32 p2, UINT32 p3, UINT32 p4) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4);
    }
}

void LogMsg_5(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1, UINT32 p2, UINT32 p3, UINT32 p4, UINT32 p5) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4, p5);
    }
}

void LogMsg_6(UINT32 trace_set_mask, const char* fmt_str, UINT32 p1, UINT32 p2, UINT32 p3, UINT32 p4, UINT32 p5, UINT32 p6) {
    if (!bte_log_disabled) {
        LogMsg(trace_set_mask, fmt_str, p1, p2, p3, p4, p5, p6);
    }
}

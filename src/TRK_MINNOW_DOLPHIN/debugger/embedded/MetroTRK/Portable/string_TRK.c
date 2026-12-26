#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/string_TRK.h"

// In this SDK the debugger library provides the strlen that the whole game links to.
int strlen(const char *str) {
    int n = -1;
    do {
        n++;
    } while (((unsigned char*)str)[n] != '\0');
    return n;
}

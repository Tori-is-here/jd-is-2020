#ifndef LIBC_STRING_H
#define LIBC_STRING_H

#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif

char* strerror(int errnum);

#ifdef __cplusplus
}
#endif

#endif
#ifndef LIBC_ERRNO_H
#define LIBC_ERRNO_H

/* The MSL header pulls in the SDK's global.h, which third-party code must not see. */
#define ESPIPE 29

#ifdef __cplusplus
extern "C" {
#endif

extern int errno;

#ifdef __cplusplus
}
#endif

#endif
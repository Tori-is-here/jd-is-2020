#ifndef LIBC_STDIO_H
#define LIBC_STDIO_H

#include <cstdio>
#include <FILE_POS.h>
#include <direct_io.h>

#define EOF (-1)
#define ferror(file) ((file)->file_state.error)

#ifdef __cplusplus
extern "C" {
#endif

FILE* fopen(const char* path, const char* mode);
size_t fread(void* buffer, size_t size, size_t count, FILE* stream);
int fputc(int c, FILE* stream);

#ifdef __cplusplus
}
#endif

#endif
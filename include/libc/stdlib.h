#ifndef LIBC_STDLIB_H
#define LIBC_STDLIB_H

#include <cstddef>
#include <abort_exit.h>
#include <alloc.h>
#include <arith.h>

#define abs(n) __abs(n)
#define labs(n) __labs(n)

#ifdef __cplusplus
extern "C" {
#endif

void* malloc(size_t size);
void* calloc(size_t count, size_t size);
void* realloc(void* ptr, size_t size);
double atof(const char* str);
char* getenv(const char* name);
int rand(void);
void srand(unsigned int seed);

#ifdef __cplusplus
}
#endif

#endif
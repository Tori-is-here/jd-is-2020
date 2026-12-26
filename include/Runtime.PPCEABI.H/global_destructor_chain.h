#ifndef RUNTIME_PPCEABI_H_GLOBAL_DESTRUCTOR_CHAIN_H
#define RUNTIME_PPCEABI_H_GLOBAL_DESTRUCTOR_CHAIN_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*DestructorFunc)(void* object, int flag);

typedef struct DestructorChain {
    struct DestructorChain* next;
    DestructorFunc destructor;
    void* object;
} DestructorChain;

void* __register_global_object(void* object, void* destructor, void* regmem);
void __destroy_global_chain(void);
int __register_atexit(void (*func)(void));

#ifdef __cplusplus
}
#endif

#endif
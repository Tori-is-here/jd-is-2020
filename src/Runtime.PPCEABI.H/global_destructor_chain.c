#include "Runtime.PPCEABI.H/global_destructor_chain.h"

#define MAX_ATEXIT_FUNCS 64

static DestructorChain atexit_funcs[MAX_ATEXIT_FUNCS];
static int atexit_curr_func = 0;
DestructorChain* __global_destructor_chain;

void* __register_global_object(void* object, void* destructor, void* regmem) {
    ((DestructorChain*)regmem)->next = __global_destructor_chain;
    ((DestructorChain*)regmem)->destructor = (DestructorFunc)destructor;
    ((DestructorChain*)regmem)->object = object;
    __global_destructor_chain = (DestructorChain*)regmem;
    return object;
}

void __destroy_global_chain(void) {
    DestructorChain* iter;

    while ((iter = __global_destructor_chain) != 0) {
        __global_destructor_chain = iter->next;
        iter->destructor(iter->object, -1);
    }
}

int __register_atexit(void (*func)(void)) {
    if (atexit_curr_func == MAX_ATEXIT_FUNCS) {
        return -1;
    }
    __register_global_object(0, (void*)func, &atexit_funcs[atexit_curr_func++]);
    return 0;
}
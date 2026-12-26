#include <revolution/base/PPCArch.h>

#ifdef __cplusplus
extern "C" {
#endif

void __init_cpp(void);
void _ExitProcess(void);

typedef void (*voidfunctionptr)();
extern voidfunctionptr _ctors[];
extern voidfunctionptr _dtors[];

void __init_user(void) {
    __init_cpp();
}

// The original keeps this out of line.
#pragma push
#pragma dont_inline on
void __init_cpp(void) {
    /**
     *	call static initializers
     */
    voidfunctionptr* constructor;
    for (constructor = _ctors; *constructor; constructor++) {
        (*constructor)();
    }
}
#pragma pop

static void __fini_cpp(void) {
    voidfunctionptr* dtor;

    for (dtor = _dtors; *dtor; dtor++) {
        (*dtor)();
    }
}

void _ExitProcess(void) {
    PPCHalt();
}

void exit(int status) {
    __fini_cpp();
    _ExitProcess();
}

#ifdef __cplusplus
}
#endif

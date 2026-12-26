#include <revolution/base/PPCArch.h>

#ifdef __cplusplus
extern "C" {
#endif

void __init_cpp(void);
void _ExitProcess(void);

typedef void (*voidfunctionptr)();
extern voidfunctionptr _ctors[];
extern voidfunctionptr _dtors[];

void __OSPSInit(void);
void __OSFPRInit(void);
void __OSCacheInit(void);

__declspec(section ".init") asm void __init_hardware(void) {
    // clang-format off
    nofralloc
    mfmsr r0
    ori r0, r0, 0x2000
    mtmsr r0
    mflr r31
    bl __OSPSInit
    bl __OSFPRInit
    bl __OSCacheInit
    mtlr r31
    blr
    // clang-format on
}

__declspec(section ".init") asm void __flush_cache(register void* addr, register unsigned int size) {
    // clang-format off
    nofralloc
    lis r5, 0xffff
    ori r5, r5, 0xfff1
    and r5, r5, r3
    subf r3, r5, r3
    add r4, r4, r3
lbl_800043A4:
    dcbst r0, r5
    sync
    icbi r0, r5
    addic r5, r5, 0x8
    subic. r4, r4, 0x8
    bge lbl_800043A4
    isync
    blr
    // clang-format on
}

asm void __init_user(void) {
    // clang-format off
    fralloc
    bl __init_cpp
    frfree
    blr
    // clang-format on
}

void __init_cpp(void) {
    /**
     *	call static initializers
     */
    voidfunctionptr* constructor;
    for (constructor = _ctors; *constructor; constructor++) {
        (*constructor)();
    }
}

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

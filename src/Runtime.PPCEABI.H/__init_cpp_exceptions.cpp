#include "Runtime.PPCEABI.H/global_destructor_chain.h"

#pragma section R ".ctors$10"
#pragma section R ".dtors$10"
#pragma section R ".dtors$15"

extern "C" {

extern char _eti_init_info[];

int __register_fragment(void* info, char* TOC);
void __unregister_fragment(int fragmentID);

void __init_cpp_exceptions(void);
void __fini_cpp_exceptions(void);

static int fragmentID = -2;

void __init_cpp_exceptions(void) {
    register char* temp;

    if (fragmentID == -2) {
        asm { mr temp, r2 }
        fragmentID = __register_fragment(_eti_init_info, temp);
    }
}

void __fini_cpp_exceptions(void) {
    if (fragmentID != -2) {
        __unregister_fragment(fragmentID);
        fragmentID = -2;
    }
}

// Nothing refers to these by name, so keep the linker from stripping them.
#pragma push
#pragma force_active on
__declspec(section ".ctors$10") extern void* const __init_cpp_exceptions_reference = __init_cpp_exceptions;
__declspec(section ".dtors$10") extern void* const __destroy_global_chain_reference = __destroy_global_chain;
__declspec(section ".dtors$15") extern void* const __fini_cpp_exceptions_reference = __fini_cpp_exceptions;
#pragma pop
}
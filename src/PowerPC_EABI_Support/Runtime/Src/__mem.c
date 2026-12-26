#ifdef __REVOLUTION_SDK__
#include <revolution.h>
#else
#include <dolphin.h>
#endif

__declspec(section ".init") asm void* memcpy(register void* dst, register const void* src, register size_t n) {
    // clang-format off
    nofralloc
    cmplwi cr1, r5, 0x0
    beqlr cr1
    cmplw cr1, r4, r3
    blt cr1, lbl_80006470
    beqlr cr1
    li r6, 0x80
    cmplw cr5, r5, r6
    blt cr5, lbl_800063B8
    clrlwi r9, r4, 29
    clrlwi r10, r3, 29
    subf r8, r10, r3
    dcbt r0, r4
    xor. r11, r10, r9
    bne lbl_80006454
    andi. r10, r10, 0x7
    beq+ lbl_80006360
    li r6, 0x8
    subf r9, r9, r6
    addi r8, r3, 0x0
    mtctr r9
    subf r5, r9, r5
lbl_8000634C:
    lbz r9, 0x0(r4)
    addi r4, r4, 0x1
    stb r9, 0x0(r8)
    addi r8, r8, 0x1
    bdnz lbl_8000634C
lbl_80006360:
    srwi r6, r5, 5
    mtctr r6
lbl_80006368:
    lfd f1, 0x0(r4)
    lfd f2, 0x8(r4)
    lfd f3, 0x10(r4)
    lfd f4, 0x18(r4)
    addi r4, r4, 0x20
    stfd f1, 0x0(r8)
    stfd f2, 0x8(r8)
    stfd f3, 0x10(r8)
    stfd f4, 0x18(r8)
    addi r8, r8, 0x20
    bdnz lbl_80006368
    andi. r6, r5, 0x1f
    beqlr
    subi r4, r4, 0x1
    mtctr r6
    subi r8, r8, 0x1
lbl_800063A8:
    lbzu r9, 0x1(r4)
    stbu r9, 0x1(r8)
    bdnz lbl_800063A8
    blr
lbl_800063B8:
    li r6, 0x14
    cmplw cr5, r5, r6
    ble cr5, lbl_80006454
    clrlwi r9, r4, 30
    clrlwi r10, r3, 30
    xor. r11, r10, r9
    bne lbl_80006454
    li r6, 0x4
    subf r9, r9, r6
    addi r8, r3, 0x0
    subf r5, r9, r5
    mtctr r9
lbl_800063E8:
    lbz r9, 0x0(r4)
    addi r4, r4, 0x1
    stb r9, 0x0(r8)
    addi r8, r8, 0x1
    bdnz lbl_800063E8
    srwi r6, r5, 4
    mtctr r6
lbl_80006404:
    lwz r9, 0x0(r4)
    lwz r10, 0x4(r4)
    lwz r11, 0x8(r4)
    lwz r12, 0xc(r4)
    addi r4, r4, 0x10
    stw r9, 0x0(r8)
    stw r10, 0x4(r8)
    stw r11, 0x8(r8)
    stw r12, 0xc(r8)
    addi r8, r8, 0x10
    bdnz lbl_80006404
    andi. r6, r5, 0xf
    beqlr
    subi r4, r4, 0x1
    mtctr r6
    subi r8, r8, 0x1
lbl_80006444:
    lbzu r9, 0x1(r4)
    stbu r9, 0x1(r8)
    bdnz lbl_80006444
    blr
lbl_80006454:
    subi r7, r4, 0x1
    subi r8, r3, 0x1
    mtctr r5
lbl_80006460:
    lbzu r9, 0x1(r7)
    stbu r9, 0x1(r8)
    bdnz lbl_80006460
    blr
lbl_80006470:
    add r4, r4, r5
    add r12, r3, r5
    li r6, 0x80
    cmplw cr5, r5, r6
    blt cr5, lbl_800064FC
    clrlwi r9, r4, 29
    clrlwi r10, r12, 29
    xor. r11, r10, r9
    bne lbl_80006580
    andi. r10, r10, 0x7
    beq+ lbl_800064AC
    mtctr r10
lbl_800064A0:
    lbzu r9, -0x1(r4)
    stbu r9, -0x1(r12)
    bdnz lbl_800064A0
lbl_800064AC:
    subf r5, r10, r5
    srwi r6, r5, 5
    mtctr r6
lbl_800064B8:
    lfd f1, -0x8(r4)
    lfd f2, -0x10(r4)
    lfd f3, -0x18(r4)
    lfd f4, -0x20(r4)
    subi r4, r4, 0x20
    stfd f1, -0x8(r12)
    stfd f2, -0x10(r12)
    stfd f3, -0x18(r12)
    stfdu f4, -0x20(r12)
    bdnz lbl_800064B8
    andi. r6, r5, 0x1f
    beqlr
    mtctr r6
lbl_800064EC:
    lbzu r9, -0x1(r4)
    stbu r9, -0x1(r12)
    bdnz lbl_800064EC
    blr
lbl_800064FC:
    li r6, 0x14
    cmplw cr5, r5, r6
    ble cr5, lbl_80006580
    clrlwi r9, r4, 30
    clrlwi r10, r12, 30
    xor. r11, r10, r9
    bne lbl_80006580
    andi. r10, r10, 0x7
    beq+ lbl_80006530
    mtctr r10
lbl_80006524:
    lbzu r9, -0x1(r4)
    stbu r9, -0x1(r12)
    bdnz lbl_80006524
lbl_80006530:
    subf r5, r10, r5
    srwi r6, r5, 4
    mtctr r6
lbl_8000653C:
    lwz r9, -0x4(r4)
    lwz r10, -0x8(r4)
    lwz r11, -0xc(r4)
    lwz r8, -0x10(r4)
    subi r4, r4, 0x10
    stw r9, -0x4(r12)
    stw r10, -0x8(r12)
    stw r11, -0xc(r12)
    stwu r8, -0x10(r12)
    bdnz lbl_8000653C
    andi. r6, r5, 0xf
    beqlr
    mtctr r6
lbl_80006570:
    lbzu r9, -0x1(r4)
    stbu r9, -0x1(r12)
    bdnz lbl_80006570
    blr
lbl_80006580:
    mtctr r5
lbl_80006584:
    lbzu r9, -0x1(r4)
    stbu r9, -0x1(r12)
    bdnz lbl_80006584
    blr
    // clang-format on
}

__declspec(section ".init") void __fill_mem(void* dst, int val, size_t n) {
    unsigned long v = (unsigned char)val;
    unsigned long i;

    ((unsigned char*)dst) = ((unsigned char*)dst) - 1;

    if (n >= 32) {
        i = (~(unsigned long)dst) & 3;

        if (i) {
            n -= i;

            do {
                *++(((unsigned char*)dst)) = v;
            } while (--i);
        }

        if (v)
            v |= v << 24 | v << 16 | v << 8;

        ((unsigned long*)dst) = ((unsigned long*)(((unsigned char*)dst) + 1)) - 1;

        i = n >> 5;

        if (i) {
            do {
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
                *++((unsigned long*)dst) = v;
            } while (--i);
        }

        i = (n & 31) >> 2;

        if (i) {
            do {
                *++((unsigned long*)dst) = v;
            } while (--i);
        }

        ((unsigned char*)dst) = ((unsigned char*)(((unsigned long*)dst) + 1)) - 1;

        n &= 3;
    }

    if (n)
        do {
            *++((unsigned char*)dst) = v;
        } while (--n);

    return;
}

__declspec(section ".init") void* memset(void* dst, int val, size_t n) {
    __fill_mem(dst, val, n);

    return dst;
}

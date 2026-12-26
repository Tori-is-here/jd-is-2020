#include "__wpad.h"

#include "cstring"

/*
 * Large integers are stored as a word count followed by that many 32-bit words,
 * least significant word first.
 */

s32 LINTCmp(u32* a, u32* b) {
    u32 aLen = a[0];
    u32 bLen = b[0];
    u32* aNum = &a[1];
    u32* bNum = &b[1];
    int i;

    if (aLen > bLen) {
        return 1;
    }
    if (aLen < bLen) {
        return -1;
    }

    for (i = aLen - 1; i >= 0; i--) {
        if (aNum[i] > bNum[i]) {
            return 1;
        }
        if (aNum[i] < bNum[i]) {
            return -1;
        }
    }

    return 0;
}

void LINTLshift(u32* dst, u32* src, s32 shift) {
    u32 len = src[0];
    u32* srcNum = &src[1];
    u32* dstNum = &dst[1];
    u64 carry;
    u32 i;
    u32 words = (u32)shift >> 5;
    u32 bits = shift & 31;

    for (i = 0; i < words; i++) {
        dstNum[i] = 0;
    }

    carry = 0;
    for (i = 0; i < len; i++) {
        carry += (u64)srcNum[i] << bits;
        dstNum[i + words] = carry & 0xFFFFFFFF;
        carry = (carry >> 32) & 0xFFFFFFFF;
    }

    dstNum[i + words] = carry;
    dst[0] = len + words;
    if (carry != 0) {
        dst[0] = len + words + 1;
    }
}

s32 LINTMsb(u32* num) {
    int i;
    u32 len = num[0];
    int bits = 32;
    u32 top = num[len];

    for (i = 0; i < 32; i++, bits--) {
        if ((0x80000000 >> i) & top) {
            break;
        }
    }

    return bits + (len - 1) * 32;
}

void LINTSub(u32* dst, u32* a, u32* b) {
    u32 i;
    u32 aLen = a[0];
    u32 bLen = b[0];
    u32* dstNum = &dst[1];
    u32* aNum = &a[1];
    u64 borrow = 0;
    u32* bNum = &b[1];

    for (i = 0; i < aLen; i++) {
        dstNum[i] = aNum[i] - (u32)borrow;
        borrow = dstNum[i] > 0xFFFFFFFF - borrow;

        if (i < bLen) {
            dstNum[i] -= bNum[i];
        }
        if (dstNum[i] > 0xFFFFFFFF - bNum[i]) {
            borrow++;
        }
    }

    while (aLen != 0 && dstNum[aLen] == 0) {
        aLen--;
    }

    dst[0] = aLen + 1;
}

void LINTMul(u32* dst, u32* a, u32* b) {
    u32 aLen = a[0];
    u32 bLen = b[0];
    u32* aNum = &a[1];
    u32* bNum = &b[1];
    u32* dstNum = &dst[1];
    u64 carry = 0;
    u64 sum;
    u32 i;
    u32 j;

    dst[0] = 1;
    memset(dstNum, 0, 0x80);

    if ((a[0] == 1 && a[1] == 0) || (b[0] == 1 && b[1] == 0)) {
        return;
    }

    for (i = 0; i < bLen; i++) {
        carry = 0;
        for (j = 0; j < aLen; j++) {
            sum = carry + dstNum[i + j] + (u64)aNum[j] * bNum[i];
            dstNum[i + j] = sum & 0xFFFFFFFF;
            carry = sum >> 32;
            carry &= 0xFFFFFFFF;
        }
        dstNum[i + j] = carry;
    }

    if (carry == 0) {
        dst[0] = aLen + bLen - 1;
    } else {
        dst[0] = aLen + bLen;
    }
}

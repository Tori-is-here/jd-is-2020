/**
 * mem_TRK.c
 * Description: memory functions that only access whole words
 */

#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/mem_TRK.h"

static inline u8 TRKReadByte(const u8* addr) {
    u32* word = (u32*)((u32)addr & ~3);
    return *word >> ((3 - ((u32)addr - (u32)word)) * 8);
}

void* TRK_memcpy(void* dst, const void* src, size_t n) {
    u32 mask;
    u32* word;
    u32 shift;
    u8* d;
    u32 data;
    u8 value;
    const u8* s;

    d = (u8*)dst;
    s = (const u8*)src;

    for (; n != 0; n--) {
        value = TRKReadByte(s);
        word = (u32*)((u32)d & ~3);
        shift = (3 - ((u32)d - (u32)word)) * 8;
        data = *word;
        mask = 0xFF << shift;
        *word = (data & ~mask) | ((value << shift) & mask);
        s++;
        d++;
    }

    return dst;
}

void* TRK_memset(void* dst, int val, size_t n) {
    u8* d = (u8*)dst;
    u8 value = val;

    for (; n != 0; n--) {
        int shift;
        u32 data;
        u32 mask;
        u32* word;

        word = (u32*)((u32)d & ~3);
        shift = (3 - ((u32)d - (u32)word)) * 8;
        data = *word;
        mask = 0xFF << shift;
        *word = (data & ~mask) | (mask & (value << shift));
        d++;
    }

    return dst;
}

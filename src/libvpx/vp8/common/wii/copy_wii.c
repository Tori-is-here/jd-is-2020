/* Wii versions of the DC-only inverse transform and the block copies. They are
 * not part of the public libvpx, and this file's name is a guess.
 */
#include "vpx_config.h"
#include "vpx_rtcd.h"

#define COPY_8(src, dst) *(long long *)(dst) = *(long long *)(src)

#define COPY_16(src, dst) \
    ((long long *)(dst))[0] = ((long long *)(src))[0]; \
    ((long long *)(dst))[1] = ((long long *)(src))[1]

/* Adds the rounded DC value to a 4x4 block. Quantization register 2 holds
 * unsigned bytes and register 5 signed halfwords.
 */
void vp8_dc_only_idct_add_wii(short input_dc, register unsigned char *pred, register int pred_stride, register unsigned char *dst, register int dst_stride)
{
    short dc[2];
    register short *pdc = dc;
    register unsigned char *pred1 = pred + pred_stride;
    register unsigned char *pred2 = pred1 + pred_stride;
    register unsigned char *pred3 = pred2 + pred_stride;
    register unsigned char *dst1 = dst + dst_stride;
    register unsigned char *dst2 = dst1 + dst_stride;
    register unsigned char *dst3 = dst2 + dst_stride;

    dc[1] = dc[0] = (input_dc + 4) >> 3;

    asm
    {
        psq_l f0, 0(pdc), 0, 5
        psq_l f1, 0(pred), 0, 2
        psq_l f2, 2(pred), 0, 2
        psq_l f3, 0(pred1), 0, 2
        psq_l f4, 2(pred1), 0, 2
        psq_l f5, 0(pred2), 0, 2
        psq_l f6, 2(pred2), 0, 2
        psq_l f7, 0(pred3), 0, 2
        psq_l f8, 2(pred3), 0, 2
        ps_add f1, f0, f1
        ps_add f2, f0, f2
        ps_add f3, f0, f3
        ps_add f4, f0, f4
        ps_add f5, f0, f5
        ps_add f6, f0, f6
        ps_add f7, f0, f7
        ps_add f8, f0, f8
        psq_st f1, 0(dst), 0, 2
        psq_st f2, 2(dst), 0, 2
        psq_st f3, 0(dst1), 0, 2
        psq_st f4, 2(dst1), 0, 2
        psq_st f5, 0(dst2), 0, 2
        psq_st f6, 2(dst2), 0, 2
        psq_st f7, 0(dst3), 0, 2
        psq_st f8, 2(dst3), 0, 2
    }
}

void vp8_copy_mem16x16_wii(unsigned char *src, int src_pitch, unsigned char *dst, int dst_pitch)
{
    __dcbt(src, 0);
    __dcbt(src + src_pitch, 0);
    __dcbt(src + src_pitch * 2, 0);
    __dcbt(src + src_pitch * 3, 0);
    __dcbt(dst, 0);
    __dcbt(dst + dst_pitch, 0);
    __dcbt(dst + dst_pitch * 2, 0);
    __dcbt(dst + dst_pitch * 3, 0);

    COPY_16(src, dst);
    __dcbt(src, src_pitch * 4);
    __dcbt(dst, dst_pitch * 4);
    COPY_16((src + src_pitch), (dst + dst_pitch));
    __dcbt(src, src_pitch * 5);
    __dcbt(dst, dst_pitch * 5);
    COPY_16((src + src_pitch * 2), (dst + dst_pitch * 2));
    __dcbt(src, src_pitch * 6);
    __dcbt(dst, dst_pitch * 6);
    COPY_16((src + src_pitch * 3), (dst + dst_pitch * 3));
    __dcbt(src, src_pitch * 7);
    __dcbt(dst, dst_pitch * 7);
    COPY_16((src + src_pitch * 4), (dst + dst_pitch * 4));
    __dcbt(src, src_pitch * 8);
    __dcbt(dst, dst_pitch * 8);
    COPY_16((src + src_pitch * 5), (dst + dst_pitch * 5));
    __dcbt(src, src_pitch * 9);
    __dcbt(dst, dst_pitch * 9);
    COPY_16((src + src_pitch * 6), (dst + dst_pitch * 6));
    __dcbt(src, src_pitch * 10);
    __dcbt(dst, dst_pitch * 10);
    COPY_16((src + src_pitch * 7), (dst + dst_pitch * 7));
    __dcbt(src, src_pitch * 11);
    __dcbt(dst, dst_pitch * 11);
    COPY_16((src + src_pitch * 8), (dst + dst_pitch * 8));
    __dcbt(src, src_pitch * 12);
    __dcbt(dst, dst_pitch * 12);
    COPY_16((src + src_pitch * 9), (dst + dst_pitch * 9));
    __dcbt(src, src_pitch * 13);
    __dcbt(dst, dst_pitch * 13);
    COPY_16((src + src_pitch * 10), (dst + dst_pitch * 10));
    __dcbt(src, src_pitch * 14);
    __dcbt(dst, dst_pitch * 14);
    COPY_16((src + src_pitch * 11), (dst + dst_pitch * 11));
    __dcbt(src, src_pitch * 15);
    __dcbt(dst, dst_pitch * 15);
    COPY_16((src + src_pitch * 12), (dst + dst_pitch * 12));
    COPY_16((src + src_pitch * 13), (dst + dst_pitch * 13));
    COPY_16((src + src_pitch * 14), (dst + dst_pitch * 14));
    COPY_16((src + src_pitch * 15), (dst + dst_pitch * 15));
}

void vp8_copy_mem8x8_wii(unsigned char *src, int src_pitch, unsigned char *dst, int dst_pitch)
{
    __dcbt(src, 0);
    __dcbt(src + src_pitch, 0);
    __dcbt(dst, 0);
    __dcbt(dst + dst_pitch, 0);

    COPY_8(src, dst);
    __dcbt(src, src_pitch * 2);
    __dcbt(dst, dst_pitch * 2);
    COPY_8((src + src_pitch), (dst + dst_pitch));
    __dcbt(src, src_pitch * 3);
    __dcbt(dst, dst_pitch * 3);
    COPY_8((src + src_pitch * 2), (dst + dst_pitch * 2));
    __dcbt(src, src_pitch * 4);
    __dcbt(dst, dst_pitch * 4);
    COPY_8((src + src_pitch * 3), (dst + dst_pitch * 3));
    __dcbt(src, src_pitch * 5);
    __dcbt(dst, dst_pitch * 5);
    COPY_8((src + src_pitch * 4), (dst + dst_pitch * 4));
    __dcbt(src, src_pitch * 6);
    __dcbt(dst, dst_pitch * 6);
    COPY_8((src + src_pitch * 5), (dst + dst_pitch * 5));
    __dcbt(src, src_pitch * 7);
    __dcbt(dst, dst_pitch * 7);
    COPY_8((src + src_pitch * 6), (dst + dst_pitch * 6));
    COPY_8((src + src_pitch * 7), (dst + dst_pitch * 7));
}

void vp8_copy_mem8x4_wii(unsigned char *src, int src_pitch, unsigned char *dst, int dst_pitch)
{
    __dcbt(src, 0);
    __dcbt(src + src_pitch, 0);
    __dcbt(dst, 0);
    __dcbt(dst + dst_pitch, 0);

    COPY_8(src, dst);
    __dcbt(src, src_pitch * 2);
    __dcbt(dst, dst_pitch * 2);
    COPY_8((src + src_pitch), (dst + dst_pitch));
    __dcbt(src, src_pitch * 3);
    __dcbt(dst, dst_pitch * 3);
    COPY_8((src + src_pitch * 2), (dst + dst_pitch * 2));
    COPY_8((src + src_pitch * 3), (dst + dst_pitch * 3));
}

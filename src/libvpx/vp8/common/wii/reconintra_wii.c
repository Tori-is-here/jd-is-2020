/* Wii versions of the whole-block intra predictors. They are not part of the
 * public libvpx, and this file's name is a guess.
 */
#include "vpx_config.h"
#include "vpx_rtcd.h"
#include "blockd.h"

/* The game calls every helper here, even the short ones */
#pragma dont_inline on

/* Splits a word into its four bytes */
#define UNPACK(word, b0, b1, b2, b3) \
    asm \
    { \
        rlwinm. b0, word, 8, 24, 31; \
        rlwinm. b1, word, 16, 24, 31; \
        rlwinm. b2, word, 24, 24, 31; \
        rlwinm. b3, word, 0, 24, 31 \
    }

/* Repeats a byte four times */
#define SPREAD(value) \
    value |= value << 8; \
    value |= value << 16

/* Limits a value to 0-255 without branching */
#define CLAMP(value, low, high) \
    high = (255 - (value)) >> 31; \
    low = (value) >> 31; \
    low = ~low; \
    high |= (value); \
    low &= high

#define PACK(b0, b1, b2, b3) \
    ((((unsigned char)(b0) << 8) | (unsigned char)(b1)) << 16) | (((unsigned char)(b2) << 8) | (unsigned char)(b3))

/* 128 repeated, used when there are no neighbouring pixels */
const unsigned char vp8_gray8_wii[16] = {
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128
};
const unsigned char vp8_gray16_wii[16] = {
    128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128
};

void vp8_predict_uv_vertical_wii(unsigned char *u, unsigned char *v, int stride, unsigned char *uabove, unsigned char *vabove)
{
    double urow, vrow;

    urow = *(double *)uabove;
    *(double *)(u) = urow;
    *(double *)(u + stride) = urow;
    vrow = *(double *)vabove;
    *(double *)(u + stride * 2) = urow;
    *(double *)(u + stride * 3) = urow;
    *(double *)(u + stride * 4) = urow;
    *(double *)(u + (stride * 4 + stride)) = urow;
    *(double *)(u + (stride * 4 + stride * 2)) = urow;
    *(double *)(u + (stride * 4 + stride * 3)) = urow;
    *(double *)(v) = vrow;
    *(double *)(v + stride) = vrow;
    *(double *)(v + stride * 2) = vrow;
    *(double *)(v + stride * 3) = vrow;
    *(double *)(v + stride * 4) = vrow;
    *(double *)(v + (stride * 4 + stride)) = vrow;
    *(double *)(v + (stride * 4 + stride * 2)) = vrow;
    *(double *)(v + (stride * 4 + stride * 3)) = vrow;
}

void vp8_predict_8x8_horizontal_wii(unsigned char *dst, int stride, unsigned char *left, int left_stride)
{
    unsigned int row0, row1, row2, row3, row4, row5, row6, row7;

    row0 = left[0];
    row1 = left[left_stride];
    row2 = left[left_stride * 2];
    row3 = left[left_stride * 3];
    row4 = left[left_stride * 4];
    row5 = left[left_stride * 4 + left_stride];
    row6 = left[left_stride * 3 * 2];
    row7 = left[left_stride * 3 + left_stride * 4];

    SPREAD(row0);
    SPREAD(row1);
    SPREAD(row2);
    SPREAD(row3);
    SPREAD(row4);
    SPREAD(row5);
    SPREAD(row6);
    SPREAD(row7);

    ((unsigned int *)dst)[0] = row0;
    ((unsigned int *)dst)[1] = row0;
    ((unsigned int *)(dst + stride))[0] = row1;
    ((unsigned int *)(dst + stride))[1] = row1;
    ((unsigned int *)(dst + stride * 2))[0] = row2;
    ((unsigned int *)(dst + stride * 2))[1] = row2;
    ((unsigned int *)(dst + stride * 3))[0] = row3;
    ((unsigned int *)(dst + stride * 3))[1] = row3;
    ((unsigned int *)(dst + stride * 4))[0] = row4;
    ((unsigned int *)(dst + stride * 4))[1] = row4;
    ((unsigned int *)(dst + (stride * 4 + stride)))[0] = row5;
    ((unsigned int *)(dst + (stride * 4 + stride)))[1] = row5;
    ((unsigned int *)(dst + (stride * 4 + stride * 2)))[0] = row6;
    ((unsigned int *)(dst + (stride * 4 + stride * 2)))[1] = row6;
    ((unsigned int *)(dst + (stride * 4 + stride * 3)))[0] = row7;
    ((unsigned int *)(dst + (stride * 4 + stride * 3)))[1] = row7;
}

void vp8_predict_uv_tm_wii(unsigned char *u, unsigned char *v, int stride, unsigned char *uabove, unsigned char *vabove, unsigned char *uleft, unsigned char *vleft, int left_stride)
{
    int vtop = vabove[-1];
    int offset = 0;
    int utop = uabove[-1];
    int i;
    int j;
    unsigned int uline[2];
    unsigned int vline[2];
    unsigned int uword0 = ((unsigned int *)uabove)[0];
    unsigned int uword1 = ((unsigned int *)uabove)[1];
    unsigned int vword0 = ((unsigned int *)vabove)[0];
    unsigned int vword1 = ((unsigned int *)vabove)[1];

    uline[0] = uword0;
    uline[1] = uword1;
    vline[0] = vword0;
    vline[1] = vword1;

    for (i = 0; i < 8; i++)
    {
        int udiff = uleft[offset] - utop;
        int vdiff = vleft[offset] - vtop;

        for (j = 0; j < 8; j += 4)
        {
            register unsigned int uw = *(unsigned int *)((unsigned char *)uline + j);
            register unsigned int vw = *(unsigned int *)((unsigned char *)vline + j);
            register int u0, u1, u2, u3;
            register int v0, v1, v2, v3;
            int sum_u0, sum_u1, sum_u2, sum_u3;
            int high_u0, high_u1, high_u2, high_u3;
            int low_u0, low_u1, low_u2, low_u3;
            int sum_v0, sum_v1, sum_v2, sum_v3;
            int high_v0, high_v1, high_v2, high_v3;
            int low_v0, low_v1, low_v2, low_v3;

            UNPACK(uw, u0, u1, u2, u3)
            UNPACK(vw, v0, v1, v2, v3)

            sum_u0 = udiff + u0;
            sum_u1 = udiff + u1;
            sum_u2 = udiff + u2;
            sum_u3 = udiff + u3;
            sum_v0 = vdiff + v0;
            sum_v1 = vdiff + v1;
            sum_v2 = vdiff + v2;
            sum_v3 = vdiff + v3;

            CLAMP(sum_u0, low_u0, high_u0);
            CLAMP(sum_u1, low_u1, high_u1);
            CLAMP(sum_u2, low_u2, high_u2);
            CLAMP(sum_u3, low_u3, high_u3);
            CLAMP(sum_v0, low_v0, high_v0);
            CLAMP(sum_v1, low_v1, high_v1);
            CLAMP(sum_v2, low_v2, high_v2);
            CLAMP(sum_v3, low_v3, high_v3);

            *(unsigned int *)(u + j) = PACK(low_u0, low_u1, low_u2, low_u3);
            *(unsigned int *)(v + j) = PACK(low_v0, low_v1, low_v2, low_v3);
        }

        u += stride;
        v += stride;
        offset += left_stride;
    }
}

void vp8_fill_uv_wii(unsigned char *u, unsigned char *v, int stride, unsigned int uvalue, unsigned int vvalue)
{
    unsigned int u16 = uvalue | (uvalue << 8);
    unsigned int u32 = u16 | (u16 << 16);
    unsigned int v16 = vvalue | (vvalue << 8);
    unsigned int v32 = v16 | (v16 << 16);
    int stride2 = stride * 2;
    int stride3 = stride * 3;
    int stride4 = stride * 4;
    int stride5 = stride + stride4;
    int stride6 = stride4 + stride2;
    int stride7 = stride4 + stride3;

    ((unsigned int *)(u))[0] = u32;
    ((unsigned int *)(u))[1] = u32;
    ((unsigned int *)(u + stride))[0] = u32;
    ((unsigned int *)(u + stride))[1] = u32;
    ((unsigned int *)(u + stride2))[0] = u32;
    ((unsigned int *)(u + stride2))[1] = u32;
    ((unsigned int *)(u + stride3))[0] = u32;
    ((unsigned int *)(u + stride3))[1] = u32;
    ((unsigned int *)(u + stride4))[0] = u32;
    ((unsigned int *)(u + stride4))[1] = u32;
    ((unsigned int *)(u + stride5))[0] = u32;
    ((unsigned int *)(u + stride5))[1] = u32;
    ((unsigned int *)(u + stride6))[0] = u32;
    ((unsigned int *)(u + stride6))[1] = u32;
    ((unsigned int *)(u + stride7))[0] = u32;
    ((unsigned int *)(u + stride7))[1] = u32;
    ((unsigned int *)(v))[0] = v32;
    ((unsigned int *)(v))[1] = v32;
    ((unsigned int *)(v + stride))[0] = v32;
    ((unsigned int *)(v + stride))[1] = v32;
    ((unsigned int *)(v + stride2))[0] = v32;
    ((unsigned int *)(v + stride2))[1] = v32;
    ((unsigned int *)(v + stride3))[0] = v32;
    ((unsigned int *)(v + stride3))[1] = v32;
    ((unsigned int *)(v + stride4))[0] = v32;
    ((unsigned int *)(v + stride4))[1] = v32;
    ((unsigned int *)(v + stride5))[0] = v32;
    ((unsigned int *)(v + stride5))[1] = v32;
    ((unsigned int *)(v + stride6))[0] = v32;
    ((unsigned int *)(v + stride6))[1] = v32;
    ((unsigned int *)(v + stride7))[0] = v32;
    ((unsigned int *)(v + stride7))[1] = v32;
}

void vp8_predict_uv_dc_above_wii(unsigned char *u, unsigned char *v, int stride, unsigned char *uabove, unsigned char *vabove)
{
    register unsigned int word0, word1;
    register unsigned int a0, a1, a2, a3, a4, a5, a6, a7;
    register unsigned int b0, b1, b2, b3, b4, b5, b6, b7;
    unsigned int usum, vsum;

    word0 = ((unsigned int *)uabove)[0];
    word1 = ((unsigned int *)uabove)[1];
    UNPACK(word0, a0, a1, a2, a3)
    UNPACK(word1, a4, a5, a6, a7)
    usum = ((a0 + a1) + (a2 + a3)) + ((a4 + a5) + (a6 + a7));

    word0 = ((unsigned int *)vabove)[0];
    word1 = ((unsigned int *)vabove)[1];
    UNPACK(word0, b0, b1, b2, b3)
    UNPACK(word1, b4, b5, b6, b7)
    vsum = ((b0 + b1) + (b2 + b3)) + ((b4 + b5) + (b6 + b7));

    vp8_fill_uv_wii(u, v, stride, (usum + 4) >> 3, (vsum + 4) >> 3);
}

void vp8_predict_uv_dc_left_wii(unsigned char *u, unsigned char *v, int stride, unsigned char *uleft, unsigned char *vleft, int left_stride)
{
    int left_stride2 = left_stride * 2;
    int left_stride3 = left_stride * 3;
    int left_stride4 = left_stride * 4;
    int left_stride5 = left_stride + left_stride4;
    int left_stride6 = left_stride3 * 2;
    int left_stride7 = left_stride3 + left_stride4;
    unsigned int usum0 = (uleft[0] + uleft[left_stride]) + (uleft[left_stride2] + uleft[left_stride3]);
    unsigned int usum1 = (uleft[left_stride4] + uleft[left_stride5]) + (uleft[left_stride6] + uleft[left_stride7]);
    unsigned int vsum0 = (vleft[0] + vleft[left_stride]) + (vleft[left_stride2] + vleft[left_stride3]);
    unsigned int vsum1 = (vleft[left_stride4] + vleft[left_stride5]) + (vleft[left_stride6] + vleft[left_stride7]);

    vp8_fill_uv_wii(u, v, stride, (usum0 + usum1 + 4) >> 3, (vsum0 + vsum1 + 4) >> 3);
}

void vp8_predict_8x8_dc_wii(unsigned char *dst, int stride, unsigned char *above, unsigned char *left, int left_stride)
{
    register unsigned int word0, word1;
    register unsigned int a0, a1, a2, a3, a4, a5, a6, a7;
    unsigned int above0, above1, left0, left1;
    unsigned int value, value16, value32;
    int left_stride2 = left_stride * 2;
    int left_stride3 = left_stride * 3;
    int left_stride4 = left_stride * 4;
    int left_stride6 = left_stride3 * 2;
    int left_stride7 = left_stride3 + left_stride4;
    int stride2 = stride * 2;
    int stride3 = stride * 3;
    int stride4 = stride * 4;
    int stride6 = stride4 + stride2;
    int stride7 = stride4 + stride3;

    word0 = ((unsigned int *)above)[0];
    word1 = ((unsigned int *)above)[1];
    UNPACK(word0, a0, a1, a2, a3)
    UNPACK(word1, a4, a5, a6, a7)

    above0 = (a0 + a1) + (a2 + a3);
    above1 = (a4 + a5) + (a6 + a7);
    left0 = (left[0] + left[left_stride]) + (left[left_stride2] + left[left_stride3]);
    left1 = (left[left_stride4] + *(unsigned char *)((int)left + (left_stride + left_stride4))) + (left[left_stride6] + left[left_stride7]);

    value = ((left0 + left1) + (above0 + above1) + 8) >> 4;
    value16 = value | (value << 8);
    value32 = value16 | (value16 << 16);

    ((unsigned int *)(dst))[0] = value32;
    ((unsigned int *)(dst))[1] = value32;
    ((unsigned int *)(dst + stride))[0] = value32;
    ((unsigned int *)(dst + stride))[1] = value32;
    ((unsigned int *)(dst + stride2))[0] = value32;
    ((unsigned int *)(dst + stride2))[1] = value32;
    ((unsigned int *)(dst + stride3))[0] = value32;
    ((unsigned int *)(dst + stride3))[1] = value32;
    ((unsigned int *)(dst + stride4))[0] = value32;
    ((unsigned int *)(dst + stride4))[1] = value32;
    ((unsigned int *)((int)dst + (stride + stride4)))[0] = value32;
    ((unsigned int *)((int)dst + (stride + stride4)))[1] = value32;
    ((unsigned int *)(dst + stride6))[0] = value32;
    ((unsigned int *)(dst + stride6))[1] = value32;
    ((unsigned int *)(dst + stride7))[0] = value32;
    ((unsigned int *)(dst + stride7))[1] = value32;
}

void vp8_predict_uv_gray_wii(unsigned char *u, unsigned char *v, int stride)
{
    double row = *(double *)vp8_gray8_wii;
    int stride2 = stride * 2;
    int stride3 = stride * 3;
    int stride4 = stride * 4;
    int stride5 = stride + stride4;
    int stride6 = stride4 + stride2;
    int stride7 = stride4 + stride3;

    *(double *)(u) = row;
    *(double *)(u + stride) = row;
    *(double *)(u + stride2) = row;
    *(double *)(u + stride3) = row;
    *(double *)(u + stride4) = row;
    *(double *)(u + stride5) = row;
    *(double *)(u + stride6) = row;
    *(double *)(u + stride7) = row;
    *(double *)(v) = row;
    *(double *)(v + stride) = row;
    *(double *)(v + stride2) = row;
    *(double *)(v + stride3) = row;
    *(double *)(v + stride4) = row;
    *(double *)(v + stride5) = row;
    *(double *)(v + stride6) = row;
    *(double *)(v + stride7) = row;
}

void vp8_build_intra_predictors_mbuv_s_wii(MACROBLOCKD *x, unsigned char *uabove_row, unsigned char *vabove_row, unsigned char *uleft, unsigned char *vleft, int left_stride, unsigned char *upred_ptr, unsigned char *vpred_ptr, int pred_stride)
{
    switch (x->mode_info_context->mbmi.uv_mode)
    {
    case V_PRED:
        vp8_predict_uv_vertical_wii(upred_ptr, vpred_ptr, pred_stride, uabove_row, vabove_row);
        break;
    case H_PRED:
        vp8_predict_8x8_horizontal_wii(upred_ptr, pred_stride, uleft, left_stride);
        vp8_predict_8x8_horizontal_wii(vpred_ptr, pred_stride, vleft, left_stride);
        break;
    case TM_PRED:
        vp8_predict_uv_tm_wii(upred_ptr, vpred_ptr, pred_stride, uabove_row, vabove_row, uleft, vleft, left_stride);
        break;
    case DC_PRED:
        if (x->up_available)
        {
            if (x->left_available)
            {
                vp8_predict_8x8_dc_wii(upred_ptr, pred_stride, uabove_row, uleft, left_stride);
                vp8_predict_8x8_dc_wii(vpred_ptr, pred_stride, vabove_row, vleft, left_stride);
            }
            else
                vp8_predict_uv_dc_above_wii(upred_ptr, vpred_ptr, pred_stride, uabove_row, vabove_row);
        }
        else if (x->left_available)
            vp8_predict_uv_dc_left_wii(upred_ptr, vpred_ptr, pred_stride, uleft, vleft, left_stride);
        else
            vp8_predict_uv_gray_wii(upred_ptr, vpred_ptr, pred_stride);
        break;
    }
}

void vp8_predict_16x16_vertical_wii(unsigned char *dst, int stride, const unsigned char *above)
{
    double row0 = ((double *)above)[0];
    double row1 = ((double *)above)[1];
    int stride2 = stride * 2;
    int stride3 = stride2 + stride;
    int stride4 = stride * 4;
    int stride5 = stride4 + stride;
    int stride6 = stride4 + stride2;
    int stride7 = stride5 + stride2;
    int stride8 = stride * 8;
    int stride9 = stride8 + stride;
    int stride10 = stride8 + stride2;
    int stride11 = stride8 + stride3;
    int stride12 = stride8 + stride4;
    int stride13 = stride8 + stride5;
    int stride14 = stride8 + stride6;
    int stride15 = stride8 + stride7;

    ((double *)(dst))[0] = row0;
    ((double *)(dst))[1] = row1;
    ((double *)(dst + stride))[0] = row0;
    ((double *)(dst + stride))[1] = row1;
    ((double *)(dst + stride2))[0] = row0;
    ((double *)(dst + stride2))[1] = row1;
    ((double *)(dst + stride3))[0] = row0;
    ((double *)(dst + stride3))[1] = row1;
    ((double *)(dst + stride4))[0] = row0;
    ((double *)(dst + stride4))[1] = row1;
    ((double *)(dst + stride5))[0] = row0;
    ((double *)(dst + stride5))[1] = row1;
    ((double *)(dst + stride6))[0] = row0;
    ((double *)(dst + stride6))[1] = row1;
    ((double *)(dst + stride7))[0] = row0;
    ((double *)(dst + stride7))[1] = row1;
    ((double *)(dst + stride8))[0] = row0;
    ((double *)(dst + stride8))[1] = row1;
    ((double *)(dst + stride9))[0] = row0;
    ((double *)(dst + stride9))[1] = row1;
    ((double *)(dst + stride10))[0] = row0;
    ((double *)(dst + stride10))[1] = row1;
    ((double *)(dst + stride11))[0] = row0;
    ((double *)(dst + stride11))[1] = row1;
    ((double *)(dst + stride12))[0] = row0;
    ((double *)(dst + stride12))[1] = row1;
    ((double *)(dst + stride13))[0] = row0;
    ((double *)(dst + stride13))[1] = row1;
    ((double *)(dst + stride14))[0] = row0;
    ((double *)(dst + stride14))[1] = row1;
    ((double *)(dst + stride15))[0] = row0;
    ((double *)(dst + stride15))[1] = row1;
}

void vp8_predict_16x16_horizontal_wii(unsigned char *dst, int stride, unsigned char *left, int left_stride)
{
    unsigned int p0 = left[0];
    unsigned int p1 = left[left_stride];
    unsigned int p2 = left[left_stride * 2];
    unsigned int p3 = left[left_stride * 3];
    unsigned int p4 = left[left_stride * 4];
    unsigned int p5 = left[left_stride * 5];
    unsigned int p6 = left[left_stride * 6];
    unsigned int p7 = left[left_stride * 7];
    unsigned int p8 = left[left_stride * 8];
    unsigned int p9 = left[left_stride * 9];
    unsigned int p10 = left[left_stride * 10];
    unsigned int p11 = left[left_stride * 11];
    unsigned int p12 = left[left_stride * 12];
    unsigned int p13 = left[left_stride * 13];
    unsigned int p14 = left[left_stride * 14];
    unsigned int p15 = left[left_stride * 15];
    unsigned int h0 = p0 | (p0 << 8);
    unsigned int w0 = h0 | (h0 << 16);
    unsigned int h1 = p1 | (p1 << 8);
    unsigned int w1 = h1 | (h1 << 16);
    unsigned int h2 = p2 | (p2 << 8);
    unsigned int w2 = h2 | (h2 << 16);
    unsigned int h3 = p3 | (p3 << 8);
    unsigned int w3 = h3 | (h3 << 16);
    unsigned int h4 = p4 | (p4 << 8);
    unsigned int w4 = h4 | (h4 << 16);
    unsigned int h5 = p5 | (p5 << 8);
    unsigned int w5 = h5 | (h5 << 16);
    unsigned int h6 = p6 | (p6 << 8);
    unsigned int w6 = h6 | (h6 << 16);
    unsigned int h7 = p7 | (p7 << 8);
    unsigned int w7 = h7 | (h7 << 16);
    unsigned int h8 = p8 | (p8 << 8);
    unsigned int w8 = h8 | (h8 << 16);
    unsigned int h9 = p9 | (p9 << 8);
    unsigned int w9 = h9 | (h9 << 16);
    unsigned int h10 = p10 | (p10 << 8);
    unsigned int w10 = h10 | (h10 << 16);
    unsigned int h11 = p11 | (p11 << 8);
    unsigned int w11 = h11 | (h11 << 16);
    unsigned int h12 = p12 | (p12 << 8);
    unsigned int w12 = h12 | (h12 << 16);
    unsigned int h13 = p13 | (p13 << 8);
    unsigned int w13 = h13 | (h13 << 16);
    unsigned int h14 = p14 | (p14 << 8);
    unsigned int w14 = h14 | (h14 << 16);
    unsigned int h15 = p15 | (p15 << 8);
    unsigned int w15 = h15 | (h15 << 16);

    ((unsigned int *)(dst))[0] = w0;
    ((unsigned int *)(dst))[1] = w0;
    ((unsigned int *)(dst))[2] = w0;
    ((unsigned int *)(dst))[3] = w0;
    ((unsigned int *)(dst + stride))[0] = w1;
    ((unsigned int *)(dst + stride))[1] = w1;
    ((unsigned int *)(dst + stride))[2] = w1;
    ((unsigned int *)(dst + stride))[3] = w1;
    ((unsigned int *)(dst + stride * 2))[0] = w2;
    ((unsigned int *)(dst + stride * 2))[1] = w2;
    ((unsigned int *)(dst + stride * 2))[2] = w2;
    ((unsigned int *)(dst + stride * 2))[3] = w2;
    ((unsigned int *)(dst + stride * 3))[0] = w3;
    ((unsigned int *)(dst + stride * 3))[1] = w3;
    ((unsigned int *)(dst + stride * 3))[2] = w3;
    ((unsigned int *)(dst + stride * 3))[3] = w3;
    ((unsigned int *)(dst + stride * 4))[0] = w4;
    ((unsigned int *)(dst + stride * 4))[1] = w4;
    ((unsigned int *)(dst + stride * 4))[2] = w4;
    ((unsigned int *)(dst + stride * 4))[3] = w4;
    ((unsigned int *)(dst + stride * 5))[0] = w5;
    ((unsigned int *)(dst + stride * 5))[1] = w5;
    ((unsigned int *)(dst + stride * 5))[2] = w5;
    ((unsigned int *)(dst + stride * 5))[3] = w5;
    ((unsigned int *)(dst + stride * 6))[0] = w6;
    ((unsigned int *)(dst + stride * 6))[1] = w6;
    ((unsigned int *)(dst + stride * 6))[2] = w6;
    ((unsigned int *)(dst + stride * 6))[3] = w6;
    ((unsigned int *)(dst + stride * 7))[0] = w7;
    ((unsigned int *)(dst + stride * 7))[1] = w7;
    ((unsigned int *)(dst + stride * 7))[2] = w7;
    ((unsigned int *)(dst + stride * 7))[3] = w7;
    ((unsigned int *)(dst + stride * 8))[0] = w8;
    ((unsigned int *)(dst + stride * 8))[1] = w8;
    ((unsigned int *)(dst + stride * 8))[2] = w8;
    ((unsigned int *)(dst + stride * 8))[3] = w8;
    ((unsigned int *)(dst + stride * 9))[0] = w9;
    ((unsigned int *)(dst + stride * 9))[1] = w9;
    ((unsigned int *)(dst + stride * 9))[2] = w9;
    ((unsigned int *)(dst + stride * 9))[3] = w9;
    ((unsigned int *)(dst + stride * 10))[0] = w10;
    ((unsigned int *)(dst + stride * 10))[1] = w10;
    ((unsigned int *)(dst + stride * 10))[2] = w10;
    ((unsigned int *)(dst + stride * 10))[3] = w10;
    ((unsigned int *)(dst + stride * 11))[0] = w11;
    ((unsigned int *)(dst + stride * 11))[1] = w11;
    ((unsigned int *)(dst + stride * 11))[2] = w11;
    ((unsigned int *)(dst + stride * 11))[3] = w11;
    ((unsigned int *)(dst + stride * 12))[0] = w12;
    ((unsigned int *)(dst + stride * 12))[1] = w12;
    ((unsigned int *)(dst + stride * 12))[2] = w12;
    ((unsigned int *)(dst + stride * 12))[3] = w12;
    ((unsigned int *)(dst + stride * 13))[0] = w13;
    ((unsigned int *)(dst + stride * 13))[1] = w13;
    ((unsigned int *)(dst + stride * 13))[2] = w13;
    ((unsigned int *)(dst + stride * 13))[3] = w13;
    ((unsigned int *)(dst + stride * 14))[0] = w14;
    ((unsigned int *)(dst + stride * 14))[1] = w14;
    ((unsigned int *)(dst + stride * 14))[2] = w14;
    ((unsigned int *)(dst + stride * 14))[3] = w14;
    ((unsigned int *)(dst + stride * 15))[0] = w15;
    ((unsigned int *)(dst + stride * 15))[1] = w15;
    ((unsigned int *)(dst + stride * 15))[2] = w15;
    ((unsigned int *)(dst + stride * 15))[3] = w15;
}

void vp8_fill_16x16_wii(unsigned char *dst, int stride, unsigned int value)
{
    unsigned int value16 = value | (value << 8);
    unsigned int value32 = value16 | (value16 << 16);
    int stride2 = stride * 2;
    int stride3 = stride2 + stride;
    int stride4 = stride * 4;
    int stride5 = stride4 + stride;
    int stride6 = stride4 + stride2;
    int stride7 = stride5 + stride2;
    int stride8 = stride * 8;
    int stride9 = stride8 + stride;
    int stride10 = stride8 + stride2;
    int stride11 = stride8 + stride3;
    int stride12 = stride8 + stride4;
    int stride13 = stride8 + stride5;
    int stride14 = stride8 + stride6;
    int stride15 = stride8 + stride7;

    ((unsigned int *)(dst))[0] = value32;
    ((unsigned int *)(dst))[1] = value32;
    ((unsigned int *)(dst))[2] = value32;
    ((unsigned int *)(dst))[3] = value32;
    ((unsigned int *)(dst + stride))[0] = value32;
    ((unsigned int *)(dst + stride))[1] = value32;
    ((unsigned int *)(dst + stride))[2] = value32;
    ((unsigned int *)(dst + stride))[3] = value32;
    ((unsigned int *)(dst + stride2))[0] = value32;
    ((unsigned int *)(dst + stride2))[1] = value32;
    ((unsigned int *)(dst + stride2))[2] = value32;
    ((unsigned int *)(dst + stride2))[3] = value32;
    ((unsigned int *)(dst + stride3))[0] = value32;
    ((unsigned int *)(dst + stride3))[1] = value32;
    ((unsigned int *)(dst + stride3))[2] = value32;
    ((unsigned int *)(dst + stride3))[3] = value32;
    ((unsigned int *)(dst + stride4))[0] = value32;
    ((unsigned int *)(dst + stride4))[1] = value32;
    ((unsigned int *)(dst + stride4))[2] = value32;
    ((unsigned int *)(dst + stride4))[3] = value32;
    ((unsigned int *)(dst + stride5))[0] = value32;
    ((unsigned int *)(dst + stride5))[1] = value32;
    ((unsigned int *)(dst + stride5))[2] = value32;
    ((unsigned int *)(dst + stride5))[3] = value32;
    ((unsigned int *)(dst + stride6))[0] = value32;
    ((unsigned int *)(dst + stride6))[1] = value32;
    ((unsigned int *)(dst + stride6))[2] = value32;
    ((unsigned int *)(dst + stride6))[3] = value32;
    ((unsigned int *)(dst + stride7))[0] = value32;
    ((unsigned int *)(dst + stride7))[1] = value32;
    ((unsigned int *)(dst + stride7))[2] = value32;
    ((unsigned int *)(dst + stride7))[3] = value32;
    ((unsigned int *)(dst + stride8))[0] = value32;
    ((unsigned int *)(dst + stride8))[1] = value32;
    ((unsigned int *)(dst + stride8))[2] = value32;
    ((unsigned int *)(dst + stride8))[3] = value32;
    ((unsigned int *)(dst + stride9))[0] = value32;
    ((unsigned int *)(dst + stride9))[1] = value32;
    ((unsigned int *)(dst + stride9))[2] = value32;
    ((unsigned int *)(dst + stride9))[3] = value32;
    ((unsigned int *)(dst + stride10))[0] = value32;
    ((unsigned int *)(dst + stride10))[1] = value32;
    ((unsigned int *)(dst + stride10))[2] = value32;
    ((unsigned int *)(dst + stride10))[3] = value32;
    ((unsigned int *)(dst + stride11))[0] = value32;
    ((unsigned int *)(dst + stride11))[1] = value32;
    ((unsigned int *)(dst + stride11))[2] = value32;
    ((unsigned int *)(dst + stride11))[3] = value32;
    ((unsigned int *)(dst + stride12))[0] = value32;
    ((unsigned int *)(dst + stride12))[1] = value32;
    ((unsigned int *)(dst + stride12))[2] = value32;
    ((unsigned int *)(dst + stride12))[3] = value32;
    ((unsigned int *)(dst + stride13))[0] = value32;
    ((unsigned int *)(dst + stride13))[1] = value32;
    ((unsigned int *)(dst + stride13))[2] = value32;
    ((unsigned int *)(dst + stride13))[3] = value32;
    ((unsigned int *)(dst + stride14))[0] = value32;
    ((unsigned int *)(dst + stride14))[1] = value32;
    ((unsigned int *)(dst + stride14))[2] = value32;
    ((unsigned int *)(dst + stride14))[3] = value32;
    ((unsigned int *)(dst + stride15))[0] = value32;
    ((unsigned int *)(dst + stride15))[1] = value32;
    ((unsigned int *)(dst + stride15))[2] = value32;
    ((unsigned int *)(dst + stride15))[3] = value32;
}

unsigned int vp8_sum_above_16_wii(unsigned char *above)
{
    register unsigned int word0, word1, word2, word3;
    register unsigned int a0, a1, a2, a3, a4, a5, a6, a7;
    register unsigned int a8, a9, a10, a11, a12, a13, a14, a15;

    word0 = ((unsigned int *)above)[0];
    word1 = ((unsigned int *)above)[1];
    word2 = ((unsigned int *)above)[2];
    word3 = ((unsigned int *)above)[3];
    UNPACK(word0, a0, a1, a2, a3)
    UNPACK(word1, a4, a5, a6, a7)
    UNPACK(word2, a8, a9, a10, a11)
    UNPACK(word3, a12, a13, a14, a15)

    return (((a0 + a1) + (a2 + a3)) + ((a4 + a5) + (a6 + a7))) + (((a8 + a9) + (a10 + a11)) + ((a12 + a13) + (a14 + a15)));
}

unsigned int vp8_sum_left_16_wii(unsigned char *left, int left_stride)
{
    int left_stride2 = left_stride * 2;
    int left_stride3 = left_stride * 3;
    int left_stride4 = left_stride * 4;
    int left_stride5 = left_stride + left_stride4;
    int left_stride6 = left_stride3 * 2;
    int left_stride7 = left_stride3 + left_stride4;
    int left_stride8 = left_stride * 8;
    int left_stride10 = left_stride5 * 2;
    int left_stride11 = left_stride5 + left_stride6;
    int left_stride12 = left_stride6 * 2;
    int left_stride13 = left_stride8 + left_stride5;
    int left_stride14 = left_stride8 + left_stride6;
    int left_stride15 = left_stride8 + left_stride7;
    unsigned int sum0 = (left[0] + left[left_stride]) + (left[left_stride2] + left[left_stride3]);
    unsigned int sum1 = (left[left_stride4] + left[left_stride5]) + (left[left_stride6] + left[left_stride7]);
    unsigned int sum2 = (left[left_stride8] + *(unsigned char *)((int)left + (left_stride + left_stride8))) + (left[left_stride10] + left[left_stride11]);
    unsigned int sum3 = (left[left_stride12] + left[left_stride13]) + (left[left_stride14] + left[left_stride15]);

    return (sum0 + sum1) + (sum2 + sum3);
}

void vp8_build_intra_predictors_mby_s_wii(MACROBLOCKD *x, unsigned char *yabove_row, unsigned char *yleft, int left_stride, unsigned char *ypred_ptr, int y_stride)
{
    unsigned int above, left;

    switch (x->mode_info_context->mbmi.mode)
    {
    case V_PRED:
        vp8_predict_16x16_vertical_wii(ypred_ptr, y_stride, yabove_row);
        break;
    case H_PRED:
        vp8_predict_16x16_horizontal_wii(ypred_ptr, y_stride, yleft, left_stride);
        break;
    case TM_PRED:
        vp8_build_intra_predictors_mby_s_c(x, yabove_row, yleft, left_stride, ypred_ptr, y_stride);
        break;
    case DC_PRED:
        if (x->up_available)
        {
            if (x->left_available)
            {
                above = vp8_sum_above_16_wii(yabove_row);
                left = vp8_sum_left_16_wii(yleft, left_stride);
                vp8_fill_16x16_wii(ypred_ptr, y_stride, (above + left + 16) >> 5);
            }
            else
            {
                above = vp8_sum_above_16_wii(yabove_row);
                vp8_fill_16x16_wii(ypred_ptr, y_stride, (above + 8) >> 4);
            }
        }
        else if (x->left_available)
        {
            left = vp8_sum_left_16_wii(yleft, left_stride);
                vp8_fill_16x16_wii(ypred_ptr, y_stride, (left + 8) >> 4);
        }
        else
            vp8_predict_16x16_vertical_wii(ypred_ptr, y_stride, vp8_gray16_wii);
        break;
    }
}

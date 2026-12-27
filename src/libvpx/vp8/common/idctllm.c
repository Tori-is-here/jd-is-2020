/* Altered from the original libvpx 1.2.0 file to match the game. */
#include "vpx_rtcd.h"
/*
 *  Copyright (c) 2010 The WebM project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */


/****************************************************************************
 * Notes:
 *
 * This implementation makes use of 16 bit fixed point verio of two multiply
 * constants:
 *         1.   sqrt(2) * cos (pi/8)
 *         2.   sqrt(2) * sin (pi/8)
 * Becuase the first constant is bigger than 1, to maintain the same 16 bit
 * fixed point precision as the second one, we use a trick of
 *         x * a = x + x*(a-1)
 * so
 *         x * sqrt(2) * cos (pi/8) = x + x * (sqrt(2) *cos(pi/8)-1).
 **************************************************************************/
static const int cospi8sqrt2minus1 = 20091;
static const int sinpi8sqrt2      = 35468;

/* One pass over four values, which are replaced by the results */
#define IDCT_BUTTERFLY(i0, i1, i2, i3) \
    a1 = i0 + i2; \
    b1 = i0 - i2; \
    temp1 = (i1 * sinpi8sqrt2) >> 16; \
    temp2 = i3 + ((i3 * cospi8sqrt2minus1) >> 16); \
    c1 = temp1 - temp2; \
    temp1 = i1 + ((i1 * cospi8sqrt2minus1) >> 16); \
    temp2 = (i3 * sinpi8sqrt2) >> 16; \
    d1 = temp1 + temp2; \
    i0 = a1 + d1; \
    i3 = a1 - d1; \
    i1 = b1 + c1; \
    i2 = b1 - c1;

/* Rounds one result, adds the next predicted pixel, clamps it to 0-255 and
 * appends it to the output word.
 */
#define ADD_PIXEL(v) \
    asm \
    { \
        addi v, v, 4; \
        srawi v, v, 3; \
        srwi t, pred, 24; \
        add. v, v, t; \
        slwi pred, pred, 8; \
        bge L##v##a; \
        li v, 0; \
        L##v##a: \
        cmpwi v, 0xff; \
        blt L##v##b; \
        li v, 0xff; \
        L##v##b: \
        slwi out, out, 8; \
        or out, out, v; \
    }

void vp8_short_idct4x4llm_c(short *input, unsigned char *pred_ptr,
                            int pred_stride, register unsigned char *dst_ptr,
                            int dst_stride)
{
    int a1, b1, c1, d1;
    int temp1, temp2;
    register int x0 = input[0];
    register int x1 = input[1];
    register int x2 = input[2];
    register int x3 = input[3];
    register int x4 = input[4];
    register int x5 = input[5];
    register int x6 = input[6];
    register int x7 = input[7];
    register int x8 = input[8];
    register int x9 = input[9];
    register int x10 = input[10];
    register int x11 = input[11];
    register int x12 = input[12];
    register int x13 = input[13];
    register int x14 = input[14];
    register int x15 = input[15];
    register unsigned int pred;
    register unsigned int out;
    register int t;

    IDCT_BUTTERFLY(x0, x4, x8, x12)
    IDCT_BUTTERFLY(x1, x5, x9, x13)
    IDCT_BUTTERFLY(x2, x6, x10, x14)
    IDCT_BUTTERFLY(x3, x7, x11, x15)

    IDCT_BUTTERFLY(x0, x1, x2, x3)
    pred = *(unsigned int *)pred_ptr;
    ADD_PIXEL(x0)
    ADD_PIXEL(x1)
    ADD_PIXEL(x2)
    ADD_PIXEL(x3)
    asm { stw out, 0(dst_ptr) }
    pred_ptr += pred_stride;
    dst_ptr += dst_stride;

    IDCT_BUTTERFLY(x4, x5, x6, x7)
    pred = *(unsigned int *)pred_ptr;
    ADD_PIXEL(x4)
    ADD_PIXEL(x5)
    ADD_PIXEL(x6)
    ADD_PIXEL(x7)
    asm { stw out, 0(dst_ptr) }
    pred_ptr += pred_stride;
    dst_ptr += dst_stride;

    IDCT_BUTTERFLY(x8, x9, x10, x11)
    pred = *(unsigned int *)pred_ptr;
    ADD_PIXEL(x8)
    ADD_PIXEL(x9)
    ADD_PIXEL(x10)
    ADD_PIXEL(x11)
    asm { stw out, 0(dst_ptr) }
    pred_ptr += pred_stride;
    dst_ptr += dst_stride;

    IDCT_BUTTERFLY(x12, x13, x14, x15)
    pred = *(unsigned int *)pred_ptr;
    ADD_PIXEL(x12)
    ADD_PIXEL(x13)
    ADD_PIXEL(x14)
    ADD_PIXEL(x15)
    asm { stw out, 0(dst_ptr) }
}

void vp8_dc_only_idct_add_c(short input_dc, unsigned char *pred_ptr,
                            int pred_stride, unsigned char *dst_ptr,
                            int dst_stride)
{
    int a1 = ((input_dc + 4) >> 3);
    int r, c;

    for (r = 0; r < 4; r++)
    {
        for (c = 0; c < 4; c++)
        {
            int a = a1 + pred_ptr[c] ;

            if (a < 0)
                a = 0;

            if (a > 255)
                a = 255;

            dst_ptr[c] = (unsigned char) a ;
        }

        dst_ptr += dst_stride;
        pred_ptr += pred_stride;
    }

}

void vp8_short_inv_walsh4x4_c(short *input, short *mb_dqcoeff)
{
    short output[16];
    int i;
    int a1, b1, c1, d1;
    int a2, b2, c2, d2;
    short *ip = input;
    short *op = output;

    for (i = 0; i < 4; i++)
    {
        a1 = ip[0] + ip[12];
        b1 = ip[4] + ip[8];
        c1 = ip[4] - ip[8];
        d1 = ip[0] - ip[12];

        op[0] = a1 + b1;
        op[4] = c1 + d1;
        op[8] = a1 - b1;
        op[12] = d1 - c1;
        ip++;
        op++;
    }

    ip = output;
    op = output;

    for (i = 0; i < 4; i++)
    {
        a1 = ip[0] + ip[3];
        b1 = ip[1] + ip[2];
        c1 = ip[1] - ip[2];
        d1 = ip[0] - ip[3];

        a2 = a1 + b1;
        b2 = c1 + d1;
        c2 = a1 - b1;
        d2 = d1 - c1;

        op[0] = (a2 + 3) >> 3;
        op[1] = (b2 + 3) >> 3;
        op[2] = (c2 + 3) >> 3;
        op[3] = (d2 + 3) >> 3;

        ip += 4;
        op += 4;
    }

    for(i = 0; i < 16; i++)
    {
        mb_dqcoeff[i * 16] = output[i];
    }
}

void vp8_short_inv_walsh4x4_1_c(short *input, short *mb_dqcoeff)
{
    int i;
    int a1;

    a1 = ((input[0] + 3) >> 3);
    for(i = 0; i < 16; i++)
    {
        mb_dqcoeff[i * 16] = a1;
    }
}

/* Added by the game. */
void vp8_dequant_dc_idct_add_c(short *input, short *dq, unsigned char *output, int stride)
{
    vp8_dc_only_idct_add(input[0] * dq[0], output, stride, output, stride);
    input[0] = 0;
}

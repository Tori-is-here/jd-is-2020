/* Wii versions of the sub-pixel predictors: libvpx's two-pass filters, written
 * out once for each fractional position with constant weights. They are not
 * part of the public libvpx, and this file's name is a guess.
 */
#include "vpx_config.h"
#include "vpx_rtcd.h"

/* The game calls every pass here */
#pragma dont_inline on

/* The source pixel n steps away in the direction being filtered */
#define TAP(n) ((int)src_ptr[(n) * (int)pixel_step])

#define SIXTAP_FIRST_PASS(name, sum) \
    void name(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width) \
    { \
        unsigned int i, j; \
        int Temp; \
\
        for (i = 0; i < output_height; i++) \
        { \
            for (j = 0; j < output_width; j++) \
            { \
                Temp = (sum) + 64; \
                Temp = Temp >> 7; \
\
                if (Temp < 0) \
                    Temp = 0; \
                else if (Temp > 255) \
                    Temp = 255; \
\
                output_ptr[j] = Temp; \
                src_ptr++; \
            } \
\
            src_ptr += src_pixels_per_line - output_width; \
            output_ptr += output_width; \
        } \
    }

#define SIXTAP_SECOND_PASS(name, sum) \
    void name(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width) \
    { \
        unsigned int i, j; \
        int Temp; \
\
        for (i = 0; i < output_height; i++) \
        { \
            for (j = 0; j < output_width; j++) \
            { \
                Temp = (sum) + 64; \
                Temp = Temp >> 7; \
\
                if (Temp < 0) \
                    Temp = 0; \
                else if (Temp > 255) \
                    Temp = 255; \
\
                output_ptr[j] = (unsigned char)Temp; \
                src_ptr++; \
            } \
\
            src_ptr += src_pixels_per_line - output_width; \
            output_ptr += output_pitch; \
        } \
    }

#define SELECT_FILTER(offset, name, args) \
    switch (offset) \
    { \
    case 0: \
        name##_0 args; \
        break; \
    case 1: \
        name##_1 args; \
        break; \
    case 2: \
        name##_2 args; \
        break; \
    case 3: \
        name##_3 args; \
        break; \
    case 4: \
        name##_4 args; \
        break; \
    case 5: \
        name##_5 args; \
        break; \
    case 6: \
        name##_6 args; \
        break; \
    case 7: \
        name##_7 args; \
        break; \
    }

void vp8_sixtap_first_pass_0(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_1(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_2(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_3(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_4(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_5(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_6(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_first_pass_7(unsigned char *src_ptr, int *output_ptr, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_0(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_1(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_2(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_3(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_4(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_5(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_6(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);
void vp8_sixtap_second_pass_7(int *src_ptr, unsigned char *output_ptr, int output_pitch, unsigned int src_pixels_per_line, unsigned int pixel_step, unsigned int output_height, unsigned int output_width);

void vp8_sixtap_predict4x4_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    int FData[21 * 24]; /* Temp data buffer used in filtering */

    SELECT_FILTER((unsigned int)xoffset, vp8_sixtap_first_pass, (src_ptr - (2 * src_pixels_per_line), FData, src_pixels_per_line, 1, 9, 4))
    SELECT_FILTER((unsigned int)yoffset, vp8_sixtap_second_pass, (FData + 8, dst_ptr, dst_pitch, 4, 4, 4, 4))
}

SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_0, TAP(0) * 128)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_1, TAP(-1) * -6 + TAP(0) * 123 + TAP(1) * 12 + TAP(2) * -1)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_2, TAP(-2) * 2 + TAP(-1) * -11 + TAP(0) * 108 + TAP(1) * 36 + TAP(2) * -8 + TAP(3) * 1)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_3, TAP(-1) * -9 + TAP(0) * 93 + TAP(1) * 50 + TAP(2) * -6)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_4, TAP(-2) * 3 + TAP(-1) * -16 + TAP(0) * 77 + TAP(1) * 77 + TAP(2) * -16 + TAP(3) * 3)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_5, TAP(-1) * -6 + TAP(0) * 50 + TAP(1) * 93 + TAP(2) * -9)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_6, TAP(-2) * 1 + TAP(-1) * -8 + TAP(0) * 36 + TAP(1) * 108 + TAP(2) * -11 + TAP(3) * 2)
SIXTAP_FIRST_PASS(vp8_sixtap_first_pass_7, TAP(-1) * -1 + TAP(0) * 12 + TAP(1) * 123 + TAP(2) * -6)

SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_0, TAP(0) * 128)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_1, TAP(-1) * -6 + TAP(0) * 123 + TAP(1) * 12 + TAP(2) * -1)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_2, TAP(-2) * 2 + TAP(-1) * -11 + TAP(0) * 108 + TAP(1) * 36 + TAP(2) * -8 + TAP(3) * 1)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_3, TAP(-1) * -9 + TAP(0) * 93 + TAP(1) * 50 + TAP(2) * -6)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_4, TAP(-2) * 3 + TAP(-1) * -16 + TAP(0) * 77 + TAP(1) * 77 + TAP(2) * -16 + TAP(3) * 3)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_5, TAP(-1) * -6 + TAP(0) * 50 + TAP(1) * 93 + TAP(2) * -9)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_6, TAP(-2) * 1 + TAP(-1) * -8 + TAP(0) * 36 + TAP(1) * 108 + TAP(2) * -11 + TAP(3) * 2)
SIXTAP_SECOND_PASS(vp8_sixtap_second_pass_7, TAP(-1) * -1 + TAP(0) * 12 + TAP(1) * 123 + TAP(2) * -6)

void vp8_sixtap_predict8x8_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    int FData[21 * 24]; /* Temp data buffer used in filtering */

    SELECT_FILTER((unsigned int)xoffset, vp8_sixtap_first_pass, (src_ptr - (2 * src_pixels_per_line), FData, src_pixels_per_line, 1, 13, 8))
    SELECT_FILTER((unsigned int)yoffset, vp8_sixtap_second_pass, (FData + 16, dst_ptr, dst_pitch, 8, 8, 8, 8))
}

void vp8_sixtap_predict8x4_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    int FData[21 * 24]; /* Temp data buffer used in filtering */

    SELECT_FILTER((unsigned int)xoffset, vp8_sixtap_first_pass, (src_ptr - (2 * src_pixels_per_line), FData, src_pixels_per_line, 1, 9, 8))
    SELECT_FILTER((unsigned int)yoffset, vp8_sixtap_second_pass, (FData + 16, dst_ptr, dst_pitch, 8, 8, 4, 8))
}

void vp8_sixtap_predict16x16_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    int FData[21 * 24]; /* Temp data buffer used in filtering */

    SELECT_FILTER((unsigned int)xoffset, vp8_sixtap_first_pass, (src_ptr - (2 * src_pixels_per_line), FData, src_pixels_per_line, 1, 21, 16))
    SELECT_FILTER((unsigned int)yoffset, vp8_sixtap_second_pass, (FData + 32, dst_ptr, dst_pitch, 16, 16, 16, 16))
}

#define BILINEAR_FIRST_PASS(name, sum) \
    void name(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width) \
    { \
        unsigned int i, j; \
\
        for (i = 0; i < height; i++) \
        { \
            for (j = 0; j < width; j++) \
            { \
                dest_ptr[j] = ((sum) + 64) >> 7; \
                src_ptr++; \
            } \
\
            src_ptr += src_stride - width; \
            dest_ptr += width; \
        } \
    }

#define BILINEAR_SECOND_PASS(name, sum) \
    void name(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width) \
    { \
        unsigned int i, j; \
\
        for (i = 0; i < height; i++) \
        { \
            for (j = 0; j < width; j++) \
            { \
                dest_ptr[j] = ((sum) + 64) >> 7; \
                src_ptr++; \
            } \
\
            dest_ptr += dst_pitch; \
        } \
    }

void vp8_bilinear_first_pass_0(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_1(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_2(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_3(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_4(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_5(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_6(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_first_pass_7(unsigned char *__restrict src_ptr, unsigned short *__restrict dest_ptr, unsigned int src_stride, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_0(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_1(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_2(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_3(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_4(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_5(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_6(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);
void vp8_bilinear_second_pass_7(unsigned short *__restrict src_ptr, unsigned char *__restrict dest_ptr, int dst_pitch, unsigned int height, unsigned int width);

void vp8_filter_block2d_bil_wii(unsigned char *src_ptr, unsigned char *dst_ptr, unsigned int src_pitch, unsigned int dst_pitch, unsigned int xoffset, unsigned int yoffset, int Width, int Height)
{
    unsigned short FData[17 * 16]; /* Temp data buffer used in filtering */

    SELECT_FILTER(xoffset, vp8_bilinear_first_pass, (src_ptr, FData, src_pitch, Height + 1, Width))
    SELECT_FILTER(yoffset, vp8_bilinear_second_pass, (FData, dst_ptr, dst_pitch, Height, Width))
}

BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_0, (int)src_ptr[0] * 128)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_1, (int)src_ptr[0] * 112 + (int)src_ptr[1] * 16)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_2, (int)src_ptr[0] * 96 + (int)src_ptr[1] * 32)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_3, (int)src_ptr[0] * 80 + (int)src_ptr[1] * 48)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_4, (int)src_ptr[0] * 64 + (int)src_ptr[1] * 64)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_5, (int)src_ptr[0] * 48 + (int)src_ptr[1] * 80)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_6, (int)src_ptr[0] * 32 + (int)src_ptr[1] * 96)
BILINEAR_FIRST_PASS(vp8_bilinear_first_pass_7, (int)src_ptr[0] * 16 + (int)src_ptr[1] * 112)

BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_0, (int)src_ptr[0] * 128)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_1, (int)src_ptr[0] * 112 + (int)src_ptr[width] * 16)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_2, (int)src_ptr[0] * 96 + (int)src_ptr[width] * 32)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_3, (int)src_ptr[0] * 80 + (int)src_ptr[width] * 48)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_4, (int)src_ptr[0] * 64 + (int)src_ptr[width] * 64)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_5, (int)src_ptr[0] * 48 + (int)src_ptr[width] * 80)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_6, (int)src_ptr[0] * 32 + (int)src_ptr[width] * 96)
BILINEAR_SECOND_PASS(vp8_bilinear_second_pass_7, (int)src_ptr[0] * 16 + (int)src_ptr[width] * 112)

void vp8_bilinear_predict4x4_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    vp8_filter_block2d_bil_wii(src_ptr, dst_ptr, src_pixels_per_line, dst_pitch, xoffset, yoffset, 4, 4);
}

void vp8_bilinear_predict8x8_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    vp8_filter_block2d_bil_wii(src_ptr, dst_ptr, src_pixels_per_line, dst_pitch, xoffset, yoffset, 8, 8);
}

void vp8_bilinear_predict8x4_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    vp8_filter_block2d_bil_wii(src_ptr, dst_ptr, src_pixels_per_line, dst_pitch, xoffset, yoffset, 8, 4);
}

void vp8_bilinear_predict16x16_wii(unsigned char *src_ptr, int src_pixels_per_line, int xoffset, int yoffset, unsigned char *dst_ptr, int dst_pitch)
{
    vp8_filter_block2d_bil_wii(src_ptr, dst_ptr, src_pixels_per_line, dst_pitch, xoffset, yoffset, 16, 16);
}

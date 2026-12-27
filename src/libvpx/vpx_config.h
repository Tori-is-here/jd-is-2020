/*
 * vpx_config.h
 *
 * Build configuration of libvpx for this project, in place of the file that
 * the libvpx configure script writes. The values are the ones that match the
 * game.
 */

#ifndef VPX_CONFIG_H
#define VPX_CONFIG_H

#include <stdlib.h>
#include <math.h>

/* The library defines this itself */
#undef UNUSED

int rand(void);

#define RESTRICT
#define INLINE inline
#define ARCH_ARM 0
#define ARCH_MIPS 0
#define ARCH_X86 0
#define ARCH_X86_64 0
#define ARCH_PPC32 0
#define ARCH_PPC64 0
#define HAVE_EDSP 0
#define HAVE_MEDIA 0
#define HAVE_NEON 0
#define HAVE_MIPS32 0
#define HAVE_DSPR2 0
#define HAVE_MMX 0
#define HAVE_SSE 0
#define HAVE_SSE2 0
#define HAVE_SSE3 0
#define HAVE_SSSE3 0
#define HAVE_SSE4_1 0
#define HAVE_ALTIVEC 0
#define HAVE_VPX_PORTS 0
#define HAVE_STDINT_H 0
#define HAVE_ALT_TREE_LAYOUT 0
#define HAVE_PTHREAD_H 0
#define HAVE_SYS_MMAN_H 0
#define HAVE_UNISTD_H 0
#define CONFIG_DEBUG 0
#define CONFIG_FAST_UNALIGNED 1
#define CONFIG_MD5 0
#define CONFIG_DEQUANT_TOKENS 0
#define CONFIG_DC_RECON 0
#define CONFIG_RUNTIME_CPU_DETECT 1
#define CONFIG_MULTITHREAD 0
#define CONFIG_INTERNAL_STATS 0
#define CONFIG_VP8_ENCODER 1
#define CONFIG_ENCODERS 1
#define CONFIG_REALTIME_ONLY 0
#define CONFIG_ONTHEFLY_BITPACKING 0
#define CONFIG_ERROR_CONCEALMENT 0
#define CONFIG_SMALL 0
#define CONFIG_POSTPROC_VISUALIZER 0
#define CONFIG_MULTI_RES_ENCODING 0
#define CONFIG_TEMPORAL_DENOISING 1
#define CONFIG_BIG_ENDIAN 1
#define CONFIG_POSTPROC 0
#define CONFIG_VP8_DECODER 1
#define CONFIG_VP8 1
#define CONFIG_DECODERS 1
#define CONFIG_SPATIAL_RESAMPLING 1
#define CONFIG_OS_SUPPORT 0
#define USE_GLOBAL_FUNCTION_POINTERS 1
#define CONFIG_MEM_TRACKER 0
#define CONFIG_MEM_MANAGER 0
#define CONFIG_MEM_CHECKS 0

#endif /* VPX_CONFIG_H */

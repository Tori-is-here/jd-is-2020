#ifndef ENGINE_SIN_COS_H
#define ENGINE_SIN_COS_H

#include "FloatMath.h"

namespace engine {

// Two numbers in memory
struct FloatPairValue {
    f32 m_sin, m_cos;
};

extern const FloatPairValue c_sinCosLimits;
extern const FloatPairValue c_sinCos1;
extern const FloatPairValue c_sinCos2;
extern const FloatPairValue c_sinCos3;
extern const FloatPairValue c_sinCos4;
extern const FloatPairValue c_sinCos5;
extern const FloatPairValue c_sinCosFastLimits;
extern const FloatPairValue c_sinCosFast1;
extern const FloatPairValue c_sinCosFast2;

// The sine, then the cosine
inline FloatPair GetSinCos(f32 x)
{
    static const FloatPairValue s_sign4 = {-1.0f, 1.0f};
    static const f32 s_sign3 = -1.0f;
    static const f32 s_half = 3.1415927f;
    static const f32 s_threeQuarters = 4.712389f;
    static const FloatPairValue s_sign2 = {1.0f, -1.0f};
    static const f32 s_quarter = 1.5707964f;
    static const f32 s_one = 1.0f;
    register FloatPair result, c2, c3, c4, c5, one, temp, square, y;
    register const FloatPairValue *limits, *p1, *p2, *p3, *p4, *p5;
    y = Wrap(x);
    limits = &c_sinCosLimits;
    asm { psq_l temp, 0(limits), 0, 0 }
    p1 = &c_sinCos1;
    asm { psq_l result, 0(p1), 0, 0 }
    p2 = &c_sinCos2;
    asm { psq_l c2, 0(p2), 0, 0 }
    p3 = &c_sinCos3;
    asm { psq_l c3, 0(p3), 0, 0 }
    p4 = &c_sinCos4;
    asm { psq_l c4, 0(p4), 0, 0 }
    p5 = &c_sinCos5;
    asm { psq_l c5, 0(p5), 0, 0 }
    asm { lfs one, s_one }
    asm
    {
        ps_cmpu0 cr0, y, temp
        bgt secondHalf
        ps_cmpu1 cr1, y, temp
        bgt cr1, secondQuarter
        ps_mul square, y, y
        ps_madd result, result, square, c2
        ps_msub result, result, square, c3
        ps_madd result, result, square, c4
        ps_msub result, result, square, c5
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    goto done;
secondQuarter:
    asm { lfs temp, s_quarter }
    asm
    {
        ps_sub y, y, temp
        ps_sub y, temp, y
        ps_mul square, y, y
        ps_madd result, result, square, c2
        ps_msub result, result, square, c3
        ps_madd result, result, square, c4
        ps_msub result, result, square, c5
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm
    {
        la r7, s_sign2
        psq_l c2, 0(r7), 0, 0
    }
    asm
    {
        ps_mul result, result, c2
    }
    goto done;
secondHalf:
    asm { lfs temp, s_threeQuarters }
    asm
    {
        ps_cmpu0 cr0, y, temp
        bgt fourthQuarter
    }
    asm { lfs temp, s_half }
    asm
    {
        ps_sub y, y, temp
        ps_mul square, y, y
        ps_madd result, result, square, c2
        ps_msub result, result, square, c3
        ps_madd result, result, square, c4
        ps_msub result, result, square, c5
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm { lfs c2, s_sign3 }
    asm
    {
        ps_mul result, result, c2
    }
    goto done;
fourthQuarter:
    asm
    {
        ps_sub y, y, temp
    }
    asm { lfs temp, s_quarter }
    asm
    {
        ps_sub y, temp, y
        ps_mul square, y, y
        ps_madd result, result, square, c2
        ps_msub result, result, square, c3
        ps_madd result, result, square, c4
        ps_msub result, result, square, c5
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm
    {
        la r7, s_sign4
        psq_l c2, 0(r7), 0, 0
    }
    asm
    {
        ps_mul result, result, c2
    }
done:
    return result;
}

inline FloatPair GetSinCosFast(f32 x)
{
    static const FloatPairValue s_sign4 = {-1.0f, 1.0f};
    static const f32 s_sign3 = -1.0f;
    static const f32 s_half = 3.1415927f;
    static const f32 s_threeQuarters = 4.712389f;
    static const FloatPairValue s_sign2 = {1.0f, -1.0f};
    static const f32 s_quarter = 1.5707964f;
    static const f32 s_one = 1.0f;
    register FloatPair result, c2, one, temp, square, y;
    register const FloatPairValue *limits, *p1, *p2;
    y = Wrap(x);
    limits = &c_sinCosFastLimits;
    asm { psq_l temp, 0(limits), 0, 0 }
    p1 = &c_sinCosFast1;
    asm { psq_l result, 0(p1), 0, 0 }
    p2 = &c_sinCosFast2;
    asm { psq_l c2, 0(p2), 0, 0 }
    asm { lfs one, s_one }
    asm
    {
        ps_cmpu0 cr0, y, temp
        bgt secondHalf
        ps_cmpu1 cr1, y, temp
        bgt cr1, secondQuarter
        ps_mul square, y, y
        ps_msub result, result, square, c2
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    goto done;
secondQuarter:
    asm { lfs temp, s_quarter }
    asm
    {
        ps_sub y, y, temp
        ps_sub y, temp, y
        ps_mul square, y, y
        ps_msub result, result, square, c2
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm
    {
        la r7, s_sign2
        psq_l c2, 0(r7), 0, 0
    }
    asm
    {
        ps_mul result, result, c2
    }
    goto done;
secondHalf:
    asm { lfs temp, s_threeQuarters }
    asm
    {
        ps_cmpu0 cr0, y, temp
        bgt fourthQuarter
    }
    asm { lfs temp, s_half }
    asm
    {
        ps_sub y, y, temp
        ps_mul square, y, y
        ps_msub result, result, square, c2
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm { lfs c2, s_sign3 }
    asm
    {
        ps_mul result, result, c2
    }
    goto done;
fourthQuarter:
    asm
    {
        ps_sub y, y, temp
    }
    asm { lfs temp, s_quarter }
    asm
    {
        ps_sub y, temp, y
        ps_mul square, y, y
        ps_msub result, result, square, c2
        ps_madd temp, result, square, one
        ps_mul result, temp, y
        ps_merge01 result, result, temp
    }
    asm
    {
        la r7, s_sign4
        psq_l c2, 0(r7), 0, 0
    }
    asm
    {
        ps_mul result, result, c2
    }
done:
    return result;
}

}  // namespace engine

#endif  // ENGINE_SIN_COS_H

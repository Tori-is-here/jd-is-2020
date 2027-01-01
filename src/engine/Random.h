#ifndef ENGINE_RANDOM_H
#define ENGINE_RANDOM_H

#include "SystemAdapter.h"

namespace engine {

// Makes numbers that look random
class RandomGenerator {
public:
    RandomGenerator(u32 x, u32 z)
    {
        m_y = 362436069;
        m_z = 521288629 + z;
        m_x = 123456789 + x;
    }

    // The clock gives the first numbers
    static RandomGenerator& Get()
    {
        f64 time = GetSystem() ? GetSystem()->GetSeconds() : 0.0;
        u32 seconds = u32(time);
        u32 fraction = u32(10000.0 * (time - seconds));
        static RandomGenerator s_generator(fraction, seconds);
        return s_generator;
    }

    // "Xorshift RNGs" by George Marsaglia explains it
    u32 GetNext()
    {
        m_x ^= m_x << 16;
        m_x ^= m_x >> 5;
        m_x ^= m_x << 1;
        u32 x = m_x;
        m_x = m_y;
        m_y = m_z;
        m_z = m_y ^ (x ^ m_x);
        return m_z;
    }
    u32 GetBits()
    {
        u32 x = GetNext();
        return x >> 1 | (x >> 7 & 1) << 31;
    }
    // From 0 to max
    u32 GetInteger(u32 max) { return max == 0 ? 0 : GetBits() % (max + 1); }
    // From 0 to 1
    f32 GetFloat()
    {
        u32 bits = GetBits() >> 9 | 0x3F800000;
        return reinterpret_cast<const f32&>(bits) - 1.0f;
    }
    f32 GetFloat(f32 min, f32 max) { return min + (max - min) * GetFloat(); }

private:
    u32 m_x, m_y, m_z;
};

}  // namespace engine

#endif  // ENGINE_RANDOM_H

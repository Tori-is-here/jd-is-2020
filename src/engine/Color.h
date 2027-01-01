#ifndef ENGINE_COLOR_H
#define ENGINE_COLOR_H

#include "Archive.h"
#include "FloatMath.h"

namespace engine {

class Color {
public:
    Color() : m_r(0.0f), m_g(0.0f), m_b(0.0f), m_a(0.0f) {}
    Color(f32 a, f32 r, f32 g, f32 b)
    {
        m_a = a;
        m_r = r;
        m_g = g;
        m_b = b;
    }
    Color& operator=(const Color& x)
    {
        m_b = x.m_b;
        m_g = x.m_g;
        m_r = x.m_r;
        m_a = x.m_a;
        return *this;
    }

    bbool operator==(const Color& x) const { return m_r == x.m_r && m_g == x.m_g && m_b == x.m_b && m_a == x.m_a; }

    void SetAlpha(f32 x) { m_a = x; }
    const f32& GetAlpha() const { return m_a; }

    static const Color& Zero()
    {
        static const Color s_color(0.0f, 0.0f, 0.0f, 0.0f);
        return s_color;
    }
    static const Color& White()
    {
        static const Color s_color(1.0f, 1.0f, 1.0f, 1.0f);
        return s_color;
    }
    static const Color& Black()
    {
        static const Color s_color(1.0f, 0.0f, 0.0f, 0.0f);
        return s_color;
    }
    static const Color& Grey()
    {
        static const Color s_color(1.0f, 0.5f, 0.5f, 0.5f);
        return s_color;
    }
    static const Color& Red()
    {
        static const Color s_color(1.0f, 1.0f, 0.0f, 0.0f);
        return s_color;
    }
    static const Color& Pink()
    {
        static const Color s_color(1.0f, 1.0f, 0.0f, 0.5f);
        return s_color;
    }

    void Serialize(Archive& archive);

    f32 m_r, m_g, m_b, m_a;
};

inline Color operator+(const Color& a, const Color& b) { return Color(a.m_a + b.m_a, a.m_r + b.m_r, a.m_g + b.m_g, a.m_b + b.m_b); }
inline Color operator-(const Color& a, const Color& b) { return Color(a.m_a - b.m_a, a.m_r - b.m_r, a.m_g - b.m_g, a.m_b - b.m_b); }
inline Color operator*(const Color& a, f32 b) { return Color(a.m_a * b, a.m_r * b, a.m_g * b, a.m_b * b); }

inline Color operator*(const Color& a, const Color& b) { return Color(a.m_a * b.m_a, a.m_r * b.m_r, a.m_g * b.m_g, a.m_b * b.m_b); }

// a at 0, b at 1
inline Color Mix(const Color& a, const Color& b, f32 position)
{
    if (position >= 0.98f)
        return b;
    if (position <= 0.02f)
        return a;
    return a * (1.0f - position) + b * position;
}

// A color in one number. The alpha value is in the lowest byte
class ColorInteger {
public:
    ColorInteger() {}
    explicit ColorInteger(u32 value) : m_value(value) {}
    explicit ColorInteger(const Color& x)
    {
        f32 b = Min(255.0f, Max(256.0f * x.m_b, 0.0f));
        f32 g = Min(255.0f, Max(256.0f * x.m_g, 0.0f));
        f32 a = Min(255.0f, Max(256.0f * x.m_a, 0.0f));
        f32 r = Min(255.0f, Max(256.0f * x.m_r, 0.0f));
        m_value = (s32(a) & 0xFF) | (s32(r) & 0xFF) << 24 | (s32(g) & 0xFF) << 16 | (s32(b) & 0xFF) << 8;
    }

    u32 GetValue() const { return m_value; }
    Color GetColor() const
    {
        f32 a = f32(u8(m_value)) * 0.003921569f;
        f32 r = f32(u8(m_value >> 24)) * 0.003921569f;
        f32 g = f32(u8(m_value >> 16)) * 0.003921569f;
        f32 b = f32(u8(m_value >> 8)) * 0.003921569f;
        return Color(a, r, g, b);
    }
    bbool operator==(const ColorInteger& x) const { return m_value == x.m_value; }
    void SetAlpha(f32 x) { SetLowestByte(s32(Min(255.0f, Max(256.0f * x, 0.0f))) & 0xFF); }
    void SetLowestByte(u32 x) { m_value = (m_value & ~0xFF) | x; }
    // Of a number whose alpha value is in the highest byte
    void SetHighestByte(u32 x)
    {
        m_value &= 0xFFFFFF;
        m_value |= x << 24;
    }

    // The alpha value is in the highest byte of the archive's number
    void Serialize(Archive& archive);

private:
    u32 m_value;
};

}  // namespace engine

#endif  // ENGINE_COLOR_H

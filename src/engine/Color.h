#ifndef ENGINE_COLOR_H
#define ENGINE_COLOR_H

#include "Archive.h"

namespace engine {

class Color {
public:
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

private:
    f32 m_r, m_g, m_b, m_a;
};

// A color in one number. The alpha value is in the lowest byte
class ColorInteger {
public:
    // The alpha value is in the highest byte of the archive's number
    void Serialize(Archive& archive);

private:
    u32 m_value;
};

}  // namespace engine

#endif  // ENGINE_COLOR_H

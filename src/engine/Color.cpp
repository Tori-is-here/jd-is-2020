#include "Color.h"

namespace engine {

void Color::Serialize(Archive& archive)
{
    archive.Serialize(reinterpret_cast<u32&>(m_b));
    archive.Serialize(reinterpret_cast<u32&>(m_g));
    archive.Serialize(reinterpret_cast<u32&>(m_r));
    archive.Serialize(reinterpret_cast<u32&>(m_a));
}

static inline u32 MakeInteger(u8 a, u8 b, u8 c, u8 d) { return a << 24 | b << 16 | c << 8 | d; }

void ColorInteger::Serialize(Archive& archive)
{
    if (archive.IsReading())
    {
        archive.Serialize(m_value);
        m_value = static_cast<u8>(m_value >> 24) | static_cast<u8>(m_value >> 16) << 24 | static_cast<u8>(m_value >> 8) << 16 |
                  static_cast<u8>(m_value) << 8;
    }
    else
    {
        u32 value = MakeInteger(m_value, m_value >> 24, m_value >> 16, m_value >> 8);
        archive.Serialize(value);
    }
}

}  // namespace engine

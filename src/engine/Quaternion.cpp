#include "Quaternion.h"

#include <math.h>

namespace engine {

Quaternion& Quaternion::Set(const Vec4& axis, const Vec4& angle)
{
    f32 s, c;
    f32 half = 0.5f * angle.m_x;
    s = sin(half);
    c = cos(half);
    m_x = s * axis.m_x;
    m_y = s * axis.m_y;
    m_z = s * axis.m_z;
    m_w = c;
    return *this;
}

}  // namespace engine

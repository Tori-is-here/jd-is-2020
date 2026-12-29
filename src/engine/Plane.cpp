#include "Plane.h"

namespace engine {

void Plane::Set(const Vec3& a, const Vec3& b, const Vec3& c)
{
    Vec3 toB, toC;
    toB = b - a;
    toC = c - a;
    m_normal.SetCross(toB, toC);
    m_normal.Normalize();
    m_distance = Dot(m_normal, a);
}

}  // namespace engine

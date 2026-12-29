#include "Transform2.h"

namespace engine {

const Transform2& Transform2::GetIdentity()
{
    static Transform2 s_identity(Vec3::c_zero, 0.0f, Vec2::c_one);
    return s_identity;
}

}  // namespace engine

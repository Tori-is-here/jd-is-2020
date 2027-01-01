#include "Engine.h"
#include "GfxAdapter.h"

#include <math.h>

namespace engine {

Camera::Camera() : m_fieldOfView(0.7853982f), m_aspectRatio(1.0f)
{
    m_tangentX = 0.46629238f;
    m_tangentY = 0.25f;
    m_position.Set(0.0f, 0.0f, 10.0f);
    m_direction = -Vec3::c_zAxis;
    m_up = Vec3::c_yAxis;
    m_near = 1.0f;
    SetUnk8(0.0f);
    m_far = 10000.0f;
    m_start = Vec2::c_zero;
    m_end = Vec2::c_one;
    m_unkB8 = 0.0f;
    m_unkC4 = 0;
    m_unkE0 = 0.0f;
    m_mirror = 0;
    m_wideMargin = 18.0f;
    m_unk1DC = 40.0f;
}

static inline void SetDirectionTo(Vec3& direction, const Vec2& position, const Vec3& center)
{
    direction.Set(position.m_x, position.m_y, 0.0f);
    direction -= center;
    direction.Normalize();
}

static inline void SetValues(f32* to, f32 x, f32 y)
{
    to[0] = x;
    to[1] = y;
}

void Camera::Unk24F0E4()
{
    Vec3 direction;
    Vec3 position;
    Vec2 position2;
    SetValues(reinterpret_cast<f32*>(&position2), m_position.m_x, m_position.m_y);
    Vec2 topLeft, topRight, bottomLeft, bottomRight;
    Apply();
    f32 x, y, z;
    z = m_position.m_z;
    y = m_position.m_y;
    x = m_position.m_x;
    position.Set(x, y, z);
    m_center = position;
    f32 screenWidth = GetGfx()->m_screenWidth, screenHeight = GetGfx()->m_screenHeight;
    f32 height = screenHeight * AbsSingle(m_end.m_y - m_start.m_y);
    f32 left = screenWidth * m_start.m_x;
    f32 top = screenHeight * m_start.m_y;
    f32 right = screenWidth * m_end.m_x;
    f32 bottom = screenHeight * m_end.m_y;
    f32 width = screenWidth * AbsSingle(m_end.m_x - m_start.m_x);
    GetGfx()->Unproject2D(Vec2(left, height * 0.5f + top), 0.0f, m_left, 1);
    GetGfx()->Unproject2D(Vec2(right, height * 0.5f + top), 0.0f, m_right, 1);
    GetGfx()->Unproject2D(Vec2(width * 0.5f + left, top), 0.0f, m_top, 1);
    GetGfx()->Unproject2D(Vec2(width * 0.5f + left, bottom), 0.0f, m_bottom, 1);
    m_left.m_x = z * m_left.m_x + x;
    m_left.m_y = z * m_left.m_y + y;
    m_right.m_x = z * m_right.m_x + x;
    m_right.m_y = z * m_right.m_y + y;
    m_top.m_x = z * m_top.m_x + x;
    m_top.m_y = z * m_top.m_y + y;
    m_bottom.m_x = z * m_bottom.m_x + x;
    m_bottom.m_y = z * m_bottom.m_y + y;

    SetDirectionTo(direction, m_left, m_center);
    if (0.0f == direction.m_z)
        direction.m_z = 0.0001f;
    m_leftDirection.m_x = direction.m_x;
    m_leftDirection.m_y = 1.0f / direction.m_z;
    SetDirectionTo(direction, m_right, m_center);
    if (0.0f == direction.m_z)
        direction.m_z = 0.0001f;
    m_rightDirection.m_x = direction.m_x;
    m_rightDirection.m_y = 1.0f / direction.m_z;
    SetDirectionTo(direction, m_top, m_center);
    if (0.0f == direction.m_z)
        direction.m_z = 0.0001f;
    m_topDirection.m_x = direction.m_y;
    m_topDirection.m_y = 1.0f / direction.m_z;
    SetDirectionTo(direction, m_bottom, m_center);
    if (0.0f == direction.m_z)
        direction.m_z = 0.0001f;
    m_bottomDirection.m_x = direction.m_y;
    m_bottomDirection.m_y = 1.0f / direction.m_z;

    Apply();
    GetGfx()->Unproject2D(Vec2(left, bottom), 0.0f, bottomLeft, 1);
    GetGfx()->Unproject2D(Vec2(right, bottom), 0.0f, bottomRight, 1);
    GetGfx()->Unproject2D(Vec2(left, top), 0.0f, topLeft, 1);
    GetGfx()->Unproject2D(Vec2(right, top), 0.0f, topRight, 1);
    topLeft.m_x = z * topLeft.m_x + x;
    topLeft.m_y = z * topLeft.m_y + y;
    topRight.m_x = z * topRight.m_x + x;
    topRight.m_y = z * topRight.m_y + y;
    bottomLeft.m_x = z * bottomLeft.m_x + x;
    bottomLeft.m_y = z * bottomLeft.m_y + y;
    bottomRight.m_x = z * bottomRight.m_x + x;
    bottomRight.m_y = z * bottomRight.m_y + y;
    m_topLeft.m_x = topLeft.m_x;
    m_topLeft.m_y = topLeft.m_y;
    m_topLeft.m_z = 0.0f;
    m_topLeft.m_x -= m_center.m_x;
    m_topLeft.m_y -= m_center.m_y;
    m_topLeft.m_z -= m_center.m_z;
    m_topLeft.Normalize();
    m_topRight.m_x = topRight.m_x;
    m_topRight.m_y = topRight.m_y;
    m_topRight.m_z = 0.0f;
    m_topRight.m_x -= m_center.m_x;
    m_topRight.m_y -= m_center.m_y;
    m_topRight.m_z -= m_center.m_z;
    m_topRight.Normalize();
    m_bottomLeft.m_x = bottomLeft.m_x;
    m_bottomLeft.m_y = bottomLeft.m_y;
    m_bottomLeft.m_z = 0.0f;
    m_bottomLeft.m_x -= m_center.m_x;
    m_bottomLeft.m_y -= m_center.m_y;
    m_bottomLeft.m_z -= m_center.m_z;
    m_bottomLeft.Normalize();
    m_bottomRight.m_x = bottomRight.m_x;
    m_bottomRight.m_y = bottomRight.m_y;
    m_bottomRight.m_z = 0.0f;
    m_bottomRight.m_x -= m_center.m_x;
    m_bottomRight.m_y -= m_center.m_y;
    m_bottomRight.m_z -= m_center.m_z;
    m_bottomRight.Normalize();
    m_unk9C = AbsSingle(m_leftDirection.m_y * m_leftDirection.m_x);
    m_unkA0 = AbsSingle(screenHeight * m_unk9C / screenWidth);
    UpdateTangents();
}

void Camera::UpdateTangents()
{
    f32 angle = m_fieldOfView;
    m_tangentX = AbsSingle(f32(tan(angle)));
    f32 width = GetGfx()->m_screenWidth, height = GetGfx()->m_screenHeight;
    if (0.0f != width)
        angle = angle * height / width;
    m_tangentY = AbsSingle(f32(tan(angle)));
}

static inline void GetPointAt(const Vec3& direction, const Vec3& center, f32 depth, Vec2& result)
{
    if (0.0f != direction.m_z)
    {
        f32 distance = (depth - center.m_z) / direction.m_z;
        result.m_x = distance * direction.m_x + center.m_x;
        result.m_y = distance * direction.m_y + center.m_y;
    }
}

void Camera::GetCorners(f32 depth, Vec2* corners) const
{
    GetPointAt(m_topLeft, m_center, depth, corners[0]);
    GetPointAt(m_topRight, m_center, depth, corners[1]);
    GetPointAt(m_bottomLeft, m_center, depth, corners[2]);
    GetPointAt(m_bottomRight, m_center, depth, corners[3]);
}

Aabb Camera::GetBounds(f32 depth) const
{
    Vec2 min, max;
    GetPointAt(m_bottomLeft, m_center, depth, min);
    GetPointAt(m_topRight, m_center, depth, max);
    return Aabb(min, max);
}

void Camera::SetPosition(const Vec3& x) { m_position = x; }

void Camera::SetDirection(const Vec3& x)
{
    m_direction = x;
    m_direction.Normalize();
}

void Camera::SetUp(const Vec3& x) { m_up = x; }

void Camera::UpdateAspectRatio()
{
    f32 width = GetGfx()->m_screenWidth, height = GetGfx()->m_screenHeight;
    if (0.0f == width)
    {
        width = 1.0f;
        height = width;
    }
    m_aspectRatio = width * AbsSingle(GetWidth()) / (height * AbsSingle(GetHeight()));
    m_near = 1.0f;
    SetUnk8(0.0f);
}

void Camera::Apply() { GetGfx()->SetClipArea(*this); }

void Camera::SetUnkE0(f32 x) { m_unkE0 = x; }

}  // namespace engine

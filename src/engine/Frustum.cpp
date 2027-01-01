#include "Engine.h"

#include <math.h>

namespace engine {

void Frustum::Set(const Vec3& position, const Vec3& direction, const Vec3& up, f32 fieldOfView, f32 aspectRatio, f32 nearDistance)
{
    const f32 farDistance = 1000.0f;
    f32 slope = tan(0.5f * fieldOfView);
    Vec3 nearCenter, farCenter;
    Vec3 nearTopLeft, nearTopRight, nearBottomLeft, nearBottomRight;
    Vec3 farTopLeft, farTopRight, farBottomLeft, farBottomRight;

    f32 nearWidth, nearHeight, farWidth, farHeight;
    nearHeight = nearDistance * slope;
    nearWidth = nearHeight * aspectRatio;
    farHeight = farDistance * slope;
    farWidth = farHeight * aspectRatio;

    nearCenter = position + nearDistance * direction;
    farCenter = position + farDistance * direction;

    Vec3 right;
    right.SetCross(direction, up);
    right.Normalize();

    nearTopLeft = nearCenter + nearHeight * up - nearWidth * right;
    nearTopRight = nearCenter + nearHeight * up + nearWidth * right;
    nearBottomLeft = nearCenter - nearHeight * up - nearWidth * right;
    nearBottomRight = nearCenter - nearHeight * up + nearWidth * right;
    farTopLeft = farCenter + farHeight * up - farWidth * right;
    farTopRight = farCenter + farHeight * up + farWidth * right;
    farBottomLeft = farCenter - farHeight * up - farWidth * right;
    farBottomRight = farCenter - farHeight * up + farWidth * right;

    m_planes[Plane_Top].Set(nearTopLeft, farTopRight, farTopLeft);
    m_planes[Plane_Bottom].Set(nearBottomLeft, farBottomLeft, farBottomRight);
    m_planes[Plane_Left].Set(nearTopLeft, farTopLeft, farBottomLeft);
    m_planes[Plane_Right].Set(nearTopRight, farBottomRight, farTopRight);
    m_planes[Plane_Near].Set(nearTopLeft, nearBottomLeft, nearTopRight);
    // No plane needs this corner, but the game keeps all of it in memory
    f32 unused = (&nearBottomRight.m_x)[0];
}

}  // namespace engine

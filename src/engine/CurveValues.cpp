#include "CurveValues.h"

namespace engine {

void SetValues(CurveValues<1>& values, const BezierCurveFloat& curve, f64 time) { values.Set(0, curve, time); }

void SetValues(CurveValues<1>& values, const BezierCurveFloat& curve, f32 value) { values.SetValue(0, curve, value); }

void SetValues(CurveValues<2>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, f64 time)
{
    values.Set(0, x, time);
    values.Set(1, y, time);
}

Vec2 AddValues(const CurveValues<2>& values, const Vec2& otherwise, const Vec2& base)
{
    Vec2 result;
    result.m_x = values.AddTo(0, otherwise.m_x, base.m_x);
    result.m_y = values.AddTo(1, otherwise.m_y, base.m_y);
    return result;
}

void SetValues(CurveValues<2>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, f32 value)
{
    values.SetValue(0, x, value);
    values.SetValue(1, y, value);
}

void SetValues(CurveValues<3>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, const BezierCurveFloat& z, f64 time)
{
    values.Set(0, x, time);
    values.Set(1, y, time);
    values.Set(2, z, time);
}

void SetValues(CurveValues<3>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, const BezierCurveFloat& z, f32 value)
{
    values.SetValue(0, x, value);
    values.SetValue(1, y, value);
    values.SetValue(2, z, value);
}

Vec3 AddValues(const CurveValues<3>& values, const Vec3& otherwise, const Vec3& base)
{
    Vec3 result;
    result.m_x = values.AddTo(0, otherwise.m_x, base.m_x);
    result.m_y = values.AddTo(1, otherwise.m_y, base.m_y);
    result.m_z = values.AddTo(2, otherwise.m_z, base.m_z);
    return result;
}

template <u32 N>
void CurveValues<N>::Set(u32 i, const BezierCurveFloat& curve, f64 time)
{
    m_values[i] = curve.GetValue(time);
    m_isSet[i] = !curve.IsEmpty();
}

template <u32 N>
void CurveValues<N>::SetValue(u32 i, const BezierCurveFloat& curve, f32 value)
{
    m_values[i] = value;
    m_isSet[i] = !curve.IsEmpty();
}

template <u32 N>
f32 CurveValues<N>::AddTo(u32 i, f32 otherwise, f32 base) const
{
    if (m_isSet[i])
        return base + m_values[i];
    return otherwise;
}

}  // namespace engine

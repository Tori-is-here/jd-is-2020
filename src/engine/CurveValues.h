#ifndef ENGINE_CURVE_VALUES_H
#define ENGINE_CURVE_VALUES_H

#include "BezierCurveFloat.h"
#include "Vec.h"

namespace engine {

// The values that some curves have at one time. A curve without keys has none.
// All names are guesses
template <u32 N>
struct CurveValues {
    void Set(u32 i, const BezierCurveFloat& curve, f64 time);
    // Gives the same value to all times
    void SetValue(u32 i, const BezierCurveFloat& curve, f32 value);
    f32 GetValue(u32 i) const { return m_values[i]; }
    f32 AddTo(u32 i, f32 otherwise, f32 base) const;

    f32 m_values[N];
    bbool m_isSet[N];
};

void SetValues(CurveValues<1>& values, const BezierCurveFloat& curve, f64 time);
void SetValues(CurveValues<1>& values, const BezierCurveFloat& curve, f32 value);
void SetValues(CurveValues<2>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, f64 time);
Vec2 AddValues(const CurveValues<2>& values, const Vec2& otherwise, const Vec2& base);
void SetValues(CurveValues<2>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, f32 value);
void SetValues(CurveValues<3>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, const BezierCurveFloat& z, f64 time);
void SetValues(CurveValues<3>& values, const BezierCurveFloat& x, const BezierCurveFloat& y, const BezierCurveFloat& z, f32 value);
// Replaces values that are about 0
void AvoidZero(CurveValues<2>& values);
Vec3 AddValues(const CurveValues<3>& values, const Vec3& otherwise, const Vec3& base);

}  // namespace engine

#endif  // ENGINE_CURVE_VALUES_H

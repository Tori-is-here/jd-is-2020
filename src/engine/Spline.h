#ifndef ENGINE_SPLINE_H
#define ENGINE_SPLINE_H

#include "Vec.h"
#include "Vector.h"

namespace engine {

class Serializer;

// A value of up to three numbers at a time
struct SplineKey {
    enum Mode {
        Mode_Linear,
        Mode_CatmullRom,
        Mode_BezierTimed,  // the control points have times too
        Mode_Step,
        Mode_Bezier
    };

    SplineKey()
        : m_position(Vec3::c_zero), m_in(Vec3::c_zero), m_inTime(Vec3::c_one), m_out(Vec3::c_zero),
          m_outTime(Vec3::c_one), m_time(0.0f), m_mode(Mode_Linear), m_id(-1)
    {
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec3 m_position;
    Vec3 m_in;  // the control point before it, relative to it
    Vec3 m_inTime;
    Vec3 m_out;  // the control point after it, relative to it
    Vec3 m_outTime;
    f32 m_time;
    s32 m_mode;  // how the values up to the next key are found
    u32 m_id;
};

class Spline {
public:
    enum Loop { Loop_None, Loop_Repeat, Loop_PingPong };

    Spline();
    Spline(const Spline& x);
    ~Spline() NEVER_INLINE {}

    Spline& operator=(const Spline& x);
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    // These give whether there is a value
    bbool GetValue(f32 time, f32& value) const;
    bbool GetValue(f32 time, Vec2& value) const;
    bbool GetValue(f32 time, Vec3& value) const;

private:
    void AssignIds();
    void FindKeys(f32 time, s32& start, s32& end) const;

    u32 m_nextId;
    Vector<SplineKey> m_keys;
    f32 m_unk10;
    u32 m_loop;
    f32 m_loopTime;
};

}  // namespace engine

#endif  // ENGINE_SPLINE_H
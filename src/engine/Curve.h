#ifndef ENGINE_CURVE_H
#define ENGINE_CURVE_H

#include "Vec.h"
#include "Vector.h"

namespace engine {

class Serializer;

// A curve through points, made of cubic Bezier curves
class Curve {
public:
    struct Node {
        Node() : m_position(Vec3::c_zero), m_in(Vec3::c_zero), m_out(Vec3::c_zero) {}
        Node(const Node& x) : m_position(x.m_position), m_in(x.m_in), m_out(x.m_out) {}

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        Vec3 m_position;
        Vec3 m_in;   // the control point before it
        Vec3 m_out;  // the control point after it
    };

    // The part between two nodes
    struct Segment {
        Segment()
            : m_start(Vec3::c_zero), m_out(Vec3::c_zero), m_in(Vec3::c_zero), m_end(Vec3::c_zero), m_distance(0.0f),
              m_length(0.0f), m_sampleCount(-1), m_step(0.0f)
        {
        }

        void Set(const Node& start, const Node& end)
        {
            m_start = start.m_position;
            m_out = start.m_out;
            m_in = end.m_in;
            m_end = end.m_position;
        }
        Vec3 GetPosition(f32 t) const;
        void Sample(f32 distance, u32 count, f32 step);

        Vec3 m_start;
        Vec3 m_out;
        Vec3 m_in;
        Vec3 m_end;
        f32 m_distance;  // from the start of the curve
        f32 m_length;
        u32 m_sampleCount;
        f32 m_step;
        Vector<f32> m_samples;  // the distance at every step
    };

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    void Update(u32 sampleCount);
    void Sample(u32 count);

private:
    Vector<Segment> m_segments;
    f32 m_length;
    Vector<Node> m_nodes;
};

}  // namespace engine

#endif  // ENGINE_CURVE_H

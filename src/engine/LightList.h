#ifndef ENGINE_LIGHT_LIST_H
#define ENGINE_LIGHT_LIST_H

#include "Matrix44.h"
#include "SmallVector.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

// Shines on everything around it. The names are guesses
struct Light {
    u32 m_unk0;
    Vec3 m_position;
    f32 m_innerRadius;  // full light up to here
    f32 m_radius;
    f32 m_color[4];
};

// What a shader gets
struct LightParameters {
    Vec4 m_position;
    Vec4 m_falloff;  // is multiplied by the squared distance, is added
    Vec4 m_color;
};

class LightList {
public:
    LightList();
    ~LightList() {}

    // Finds the lights that reach something between the corners
    void FindLights(const Vec3& min, const Vec3& max);
    void ClearFound();
    // Returns the number of lights. The other parameters are 0
    u32 GetParameters(SmallVector<LightParameters, 1, 5>& result) const;

private:
    enum { c_maxLights = 3 };

    bbool IsReached(const Vec3& min, const Vec3& max, const Vec3& position, f32 radius);

    bbool m_unk0;
    u32 m_unk4;
    Vector<Light*> m_lights;
    Vector<Light*> m_found;
};

}  // namespace engine

#endif  // ENGINE_LIGHT_LIST_H

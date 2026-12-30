#ifndef ENGINE_QUAD_H
#define ENGINE_QUAD_H

#include "Mesh.h"
#include "Texture.h"

namespace engine {

// Where a picture is, and which part of the texture it shows
struct QuadParameters {
    QuadParameters() NEVER_INLINE
    {
        m_min = Vec2::c_zero;
        m_max = Vec2::c_zero;
        m_unk2C = 2;
        m_rotation = Vec3::c_zero;
        reinterpret_cast<u32&>(m_color) = 0;
    }

    void SetArea(const Aabb& x)
    {
        m_min = x.GetMin();
        m_max = x.GetMax();
    }

    Vec3 m_position;
    f32 m_unkC;
    f32 m_unk10;
    Vec2 m_size;
    ColorInteger m_color;
    TextureShape m_texturePositions;
    u32 m_unk2C;
    Vec3 m_rotation;
    Vec2 m_min;
    Vec2 m_max;
};

// Draws a picture with a material
class Quad : public QuadParameters, public Primitive {
public:
    Quad() : Primitive(0), m_material(NULL) {}
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    void SetMaterial(const Material* x)
    {
        m_material = x;
        if (x)
        {
            m_flags = 0;
            AddMaterial(*x, m_parameters.m_unk10);
        }
    }

private:
    const Material* m_material;
};

// Draws a part of a texture on the screen
class ScreenPicture : public Primitive {
public:
    ScreenPicture() : Primitive(0) {}
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    Texture* m_texture;
    f32 m_unk34;
    f32 m_unk38;
    u32 m_unk3C;
    Vec2 m_textureMin;
    Vec2 m_textureMax;
    Vec2 m_unk50;
    Vec2 m_unk58;
    Vec2 m_unk60;
};

}  // namespace engine

#endif  // ENGINE_QUAD_H

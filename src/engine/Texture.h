#ifndef ENGINE_TEXTURE_H
#define ENGINE_TEXTURE_H

#include "Map.h"
#include "Path.h"
#include "Vec.h"

namespace engine {

// Moves the points of a shape
struct ShapeDetail {
    struct Point {
        f32 m_waveFactor;
        f32 m_depth;
        Vec2 m_offset;
        f32 m_wavePhase;  // in half turns
        u32 m_color;
    };

    struct Triangle {
        u32 m_a, m_b, m_c;
    };

    bbool HasPoints() const { return m_points.size() != 0; }

    Vector<Point> m_points;
    Vector<Triangle> m_triangles;
    u8 m_unk18[0x10];
    bbool m_hasWave;
};

// A part of a texture: two corners of a rectangle, or the points of a polygon
class TextureShape {
public:
    TextureShape() { SetCorners(Vec2(0.0f, 0.0f), Vec2(1.0f, 1.0f)); }

    void SetCorners(const Vec2& a, const Vec2& b)
    {
        m_points.resize(2);
        m_points[0] = a;
        m_points[1] = b;
    }
    u32 size() const { return m_points.size(); }
    const Vec2& operator[](u32 i) const { return m_points[i]; }

private:
    Vector<Vec2> m_points;
};

// The parts of a texture that can be drawn alone. Each one is a polygon
class TextureAtlas {
public:
    typedef TextureShape Shape;

    u32 GetCount() const { return m_shapes.GetCount(); }
    bbool HasShape(s32 index) const;
    const Shape* GetShape(s32 index) const;
    const ShapeDetail* GetDetail(s32 index) const;
    const Vec2& GetSize() const { return m_size; }

private:
    u8 m_unk0[0xC];
    Map<s32, Shape> m_shapes;
    Map<s32, ShapeDetail> m_details;
    Vec2 m_size;
};

class Texture {
public:
    void AddUser();
    void RemoveUser();
    // That need it to be loaded soon
    void AddLoadingUser();
    void RemoveLoadingUser();
    void Unk2D877C();

    bbool NeedsUnk2D877C() const { return m_unkCE; }
    TextureAtlas* GetAtlas() const { return m_atlas; }
    // For the other types of resources
    void* GetData() const { return m_data; }
    void* GetModelData() const { return m_modelData; }
    const Path& GetPath() const { return m_path; }
    u32 GetWidth() const { return m_width; }
    u32 GetHeight() const { return m_height; }
    bbool IsLoaded() const { return m_isLoaded; }

    void SetUnk5C(bbool x) { m_unk5C = x; }

private:
    u32 m_unk0;
    Path m_path;
    u8 m_unk1C[0x20];
    s32 m_userCount;
    s32 m_loadingUserCount;
    u8 m_unk44[4];
    bbool m_isLoaded;
    u8 m_unk4C[8];
    void* m_data;
    void* m_modelData;  // or of a skeleton, or of an animation
    bbool m_unk5C;  // of a sound
    u8 m_unk60[0x60];
    TextureAtlas* m_atlas;
    u8 m_unkC4[0xA];
    u8 m_unkCE;
    u32 m_width;
    u32 m_height;
};

}  // namespace engine

#endif  // ENGINE_TEXTURE_H

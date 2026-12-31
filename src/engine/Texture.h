#ifndef ENGINE_TEXTURE_H
#define ENGINE_TEXTURE_H

#include "Map.h"
#include "Path.h"
#include "Resource.h"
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
    // Of a shape with four points, or with two corners of a rectangle
    void GetCorners(s32 index, Vec2* corners) const;
    const Vec2& GetSize() const { return m_size; }

private:
    u8 m_unk0[0xC];
    Map<s32, Shape> m_shapes;
    Map<s32, ShapeDetail> m_details;
    Vec2 m_size;
};

// The start of a sound's data. The names are guesses
struct SoundData {
    struct Info {
        u8 m_unk0[0x1C];
        u32 m_flags;
    };

    u8 m_unk0[0x18];
    const Info* m_info;
};

// The start of a file with a texture. The names are guesses
struct TextureHeader {
    static char s_magic[4];

    u32 m_version;
    char m_magic[4];
    u32 m_headerSize;
    u32 m_dataSize;
    u16 m_width;
    u16 m_height;
    u16 m_depth;
    u8 m_unk16[0xA];
    // How many pixels are of one kind
    u32 m_unk20;
    u32 m_unk24;
    u8 m_wrapX;
    u8 m_wrapY;
    u8 m_unk2A[2];
};

class Texture : public Resource {
public:
    Texture(const Path& path);
    virtual ~Texture() {}
    virtual u32 GetClassId() const { return 0xE54BF2CB; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xE54BF2CB)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_Texture; }
    virtual void Unk20() { m_unkCE = 1; }
    virtual bbool Load();
    virtual void UnloadData();
    virtual void Unk2C();

    void Unk2D877C();
    void SetHeader(const TextureHeader& header);

    bbool NeedsUnk2D877C() const { return m_unkCE; }
    TextureAtlas* GetAtlas() const { return m_atlas; }
    // For the other types of resources
    void* GetData() const { return m_data; }
    void* GetModelData() const { return m_modelData; }
    u32 GetWidth() const { return m_width; }
    u32 GetHeight() const { return m_height; }

    void SetUnk5C(bbool x) { m_unk5C = x; }
    // Of a sound
    bbool IsUnk5DD2EC() const { return (static_cast<const SoundData*>(m_data)->m_info->m_flags & 4) != 0; }

protected:
    void* m_data;
    void* m_modelData;  // or of a skeleton, or of an animation
    bbool m_unk5C;  // of a sound
    u8 m_unk60[0x38];
    u32 m_unk98;
    u32 m_unk9C;
    u32 m_unkA0;
    f32 m_unkA4;
    f32 m_unkA8;
    u32 m_unkAC;
    u32 m_unkB0;
    f32 m_unkB4;  // parts of the pixels
    f32 m_unkB8;
    f32 m_unkBC;
    TextureAtlas* m_atlas;
    u8* m_unkC4;
    u32 m_unkC8;
    u8 m_wrapX;
    u8 m_wrapY;
    u8 m_unkCE;
    u32 m_width;
    u32 m_height;
};

struct TextureSettings;

// One that isn't loaded, but drawn into. The name is a guess
class BlankTexture : public Texture {
public:
    BlankTexture(const Path& path);
    virtual ~BlankTexture();
    virtual void UnloadData();

    void Create(const TextureSettings& settings);

private:
    static const u32 c_memoryCount = 2;

    void* m_memories[c_memoryCount];  // if there is more than one
};

struct TextureSettings {
    u32 m_width;
    u32 m_height;
    u32 m_format;
    s32 m_type;
};

// A texture that isn't in a file, but will be drawn into
Texture* CreateBlankTexture(const TextureSettings& settings, const Path& path);
void DestroyBlankTexture(Texture* x);

}  // namespace engine

#endif  // ENGINE_TEXTURE_H

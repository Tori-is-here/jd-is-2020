#ifndef ENGINE_MESH_H
#define ENGINE_MESH_H

#include "Color.h"
#include "Material.h"
#include "Matrix44.h"
#include "Vec.h"

namespace engine {

class Serializer;
class Texture;
class VertexBuffer;

// What everything that is drawn has in common
class PrimitiveParameters {
public:
    static const char* GetTypeName();

    PrimitiveParameters() : m_color(Color::White()), m_unk10(0), m_unk14(Vec2::c_zero), m_unk1C(Vec2::c_zero) {}

    void Serialize(Serializer& serializer, u32 flags);

    Color m_color;
    u32 m_unk10;
    Vec2 m_unk14;
    Vec2 m_unk1C;
};

class Primitive {
public:
    enum Flag {
        Flag_Unk1 = 0x1
    };

    Primitive(u32 unk);

    virtual ~Primitive() {}

    void AddTexture(Texture* texture, u32 unk);

    u32 GetFlags() const { return m_flags; }
    void SetFlags(u32 x) { m_flags = x; }
    void ClearFlag(u32 x) { m_flags &= ~x; }

protected:
    u32 m_unk4;
    u32 m_flags;
    PrimitiveParameters m_parameters;
};

// An array with small counts
template <class T>
class ShortVector {
public:
    ShortVector() : m_data(NULL), m_size(0), m_capacity(0) {}

    u32 GetSize() const { return m_size; }
    T& operator[](u32 i) { return m_data[i]; }

private:
    T* m_data;
    u16 m_size;
    u16 m_capacity;
};

struct MeshVertex {
    Vec3 m_position;
    ColorInteger m_color;
    Vec2 m_texturePosition;
};

// Triangles with one material
struct MeshPart {
    u16 m_unk0;
    u16 m_first;
    u16 m_count;
};

class Mesh : public Primitive {
public:
    struct VertexFormat {
        u32 m_count;
        u32 m_format;
        u32 m_size;
        u32 m_bufferCount;
        u32 m_unk10;
    };

    struct IndexFormat {
        u32 m_count;
        u32 m_unk4;
        u32 m_unk8;
        u32 m_unkC;
    };

    Mesh();
    virtual ~Mesh();

    u32 CreateBuffers(const ShortVector<u32>& unk, const VertexFormat& vertices, const IndexFormat& indices);
    void DestroyBuffers(bbool unk);
    // The next one is used while the graphics code reads the last one
    void UseNextVertexBuffer();
    VertexBuffer* GetVertexBuffer() const;
    void LockIndices(u16*& data);
    void UnlockIndices();
    void AddPart(const Material& material);

    u32 GetPartCount() const { return m_parts.GetSize(); }
    MeshPart& GetPart(u32 i) { return m_parts[i]; }
    void SetTransform(Matrix44 x) { m_transform = x; }

private:
    ShortVector<MeshPart> m_parts;
    ShortVector<Material> m_materials;
    u32 m_currentBuffer;
    void* m_buffers;
    void* m_unk48;
    Matrix44 m_transform;
    Vec4 m_unk8C;
    Vec3 m_unk9C;
};

}  // namespace engine

#endif  // ENGINE_MESH_H

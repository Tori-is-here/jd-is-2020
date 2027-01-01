#ifndef ENGINE_MESH_H
#define ENGINE_MESH_H

#include "Aabb.h"
#include "Color.h"
#include "Material.h"
#include "Matrix44.h"
#include "Vec.h"

namespace engine {

class GfxAdapter;
struct RenderContext;
class Serializer;
class View;
class VertexBuffer;

// What everything that is drawn has in common
class PrimitiveParameters {
public:
    static const char* GetTypeName();

    PrimitiveParameters() : m_color(Color::White()), m_unk10(0), m_area() {}

    PrimitiveParameters(const Color& color, u32 unk, const Aabb& area) : m_color(color), m_unk10(unk), m_area(area) {}

    void Serialize(Serializer& serializer, u32 flags);

    bbool operator==(const PrimitiveParameters& x) const
    {
        if (ColorInteger(m_color).GetValue() != ColorInteger(x.m_color).GetValue())
            return 0;
        if (m_unk10 != x.m_unk10)
            return 0;
        return m_area == x.m_area;
    }

    static const PrimitiveParameters c_default;

    Color m_color;
    s32 m_unk10;
    Aabb m_area;
};

class Primitive {
public:
    enum Flag {
        Flag_Unk1 = 0x1
    };

    Primitive(u32 unk);

    virtual ~Primitive() {}
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx) = 0;

    void AddMaterial(const Material& material, u32 unk);
    void SetMaterial(const Material& material)
    {
        m_flags = 0;
        AddMaterial(material, m_parameters.m_unk10);
    }

    s32 GetUnk4() const { return m_unk4; }
    u32 GetFlags() const { return m_flags; }
    void SetFlags(u32 x) { m_flags = x; }
    const PrimitiveParameters& GetParameters() const { return m_parameters; }
    void SetParameters(const PrimitiveParameters& x)
    {
        m_parameters = x;
        SetBlendMode(m_parameters.m_unk10);
    }
    void SetColor(const Color& x) { m_parameters.m_color = x; }
    void SetArea(const Aabb& x)
    {
        m_parameters.m_area = x;
    }
    void SetBlendMode(u32 x);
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
    void Clear()
    {
        if (m_size)
        {
            T* data = m_data;
            for (u32 i = 0, count = m_size; i < count; ++i)
                data[i].~T();
            m_size = 0;
        }
    }
    void push_back(const T& x)
    {
        if (m_size == m_capacity)
            SetCapacity(GetGrowth(m_capacity));
        T* p = &m_data[m_size];
        new (p) T;
        *p = x;
        ++m_size;
    }
    T& operator[](u32 i) { return m_data[i]; }
    const T& operator[](u32 i) const { return m_data[i]; }

private:
    static u16 GetGrowth(u16 old)
    {
        s32 max = old * 2;
        u16 capacity = old * 3 / 2 + 4;
        if (capacity > max)
            capacity = max;
        if (capacity < 4)
            capacity = 4;
        return capacity;
    }
    void SetCapacity(u16 capacity)
    {
        if (capacity == m_capacity)
            return;
        u32 count = m_size;
        if (capacity < count)
        {
            T* p = m_data + capacity;
            for (u32 i = capacity; i < count; ++p, ++i)
                p->~T();
            m_size = capacity;
        }
        T* data = capacity ? static_cast<T*>(Allocate(capacity * sizeof(T))) : NULL;
        if (m_data)
        {
            if (m_size)
                CopyMemory(data, m_data, m_size * sizeof(T));
            Free(m_data);
        }
        m_data = data;
        m_capacity = capacity;
    }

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

// Meshes with the same one can use the same buffers
struct MeshKey {
    enum Type {
        Type_None,
        Type_Rectangle,
        Type_Shape
    };

    MeshKey() : m_owner(NULL), m_index(0), m_type(Type_None) {}
    MeshKey(const void* owner, u32 index, u32 type)
    {
        m_type = type;
        m_index = index;
        m_owner = owner;
    }

    const void* m_owner;
    u16 m_index;
    u16 m_type;
};

// What is added to the vertices, which have the number of one of these
struct MeshWaves {
    struct Offset {
        f32 m_x, m_y;
    };
    Offset m_offsets[8];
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
    Mesh(const Mesh& x);
    virtual ~Mesh();
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    u32 CreateBuffers(const MeshKey& key, const VertexFormat& vertices, const IndexFormat& indices);
    void DestroyBuffers(bbool unk);
    // The next one is used while the graphics code reads the last one
    void UseNextVertexBuffer();
    VertexBuffer* GetVertexBuffer() const;
    void LockIndices(u16*& data);
    void UnlockIndices();
    u16 AddPart(const Material& material);
    // With the number of its material
    u16 AddPart(u16 material);
    // Sends the new vertices to the memory of the graphics chip
    void Upload();
    void LockVertices(void*& data);
    void UnlockVertices();
    bbool IsReady() const;

    u32 GetPartCount() const { return m_parts.GetSize(); }
    MeshPart& GetPart(u32 i) { return m_parts[i]; }
    Material& GetMaterial(u32 i) { return m_materials[i]; }
    Material& GetPartMaterial(u32 part) { return m_materials[m_parts[part].m_unk0]; }
    const Material& GetMaterial(u32 i) const { return m_materials[i]; }
    u32 GetMaterialCount() const { return m_materials.GetSize(); }
    // NULL if there are none
    Material* GetFirstMaterial() { return m_materials.GetSize() ? &m_materials[0] : NULL; }
    void ClearParts()
    {
        m_parts.Clear();
        m_materials.Clear();
    }
    void ClearPartList() { m_parts.Clear(); }
    void ClearMaterials() { m_materials.Clear(); }
    using Primitive::AddMaterial;
    // Returns its number
    u16 AddMaterial(const Material& material)
    {
        u16 index = m_materials.GetSize();
        m_materials.push_back(material);
        Primitive::AddMaterial(material, m_parameters.m_unk10);
        return index;
    }
    void CreateWaves() { m_waves = new (MemoryId_Mesh, 0x10) MeshWaves; }
    void DestroyWaves()
    {
        if (!m_waves)
            return;
        if (m_waves)
            FreeAligned(m_waves);
        m_waves = NULL;
    }
    void SetWaves(const MeshWaves& x) { *m_waves = x; }
    void SetTransform(const Matrix44& x) { m_transform = x; }
    Matrix44& GetTransform() { return m_transform; }

private:
    ShortVector<MeshPart> m_parts;
    ShortVector<Material> m_materials;
    u32 m_currentBuffer;
    void* m_buffers;
    MeshWaves* m_waves;  // or NULL
    Matrix44 m_transform;
    Vec4 m_unk8C;
    Vec3 m_unk9C;
};

// One that isn't drawn outside of the picture
class BoundedMesh : public Mesh {
public:
    BoundedMesh() : m_depth(0.0f) { m_bounds.SetEmpty(); }
    virtual ~BoundedMesh() {}
    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    bbool IsVisible(const View* view) const;
    void SetBounds(const Aabb& bounds, f32 depth);
    void ClearBounds() { m_bounds.SetEmpty(); }
    void AddBounds(const Aabb& bounds, f32 depth)
    {
        if (!m_bounds.IsValid())
            SetBounds(bounds, depth);
        else
            m_bounds.Add(bounds);
    }
    const Aabb& GetBounds() const { return m_bounds; }
    f32 GetDepth() const { return m_depth; }

private:
    Aabb m_bounds;
    f32 m_depth;
};

}  // namespace engine

#endif  // ENGINE_MESH_H

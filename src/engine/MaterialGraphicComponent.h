#ifndef ENGINE_MATERIAL_GRAPHIC_COMPONENT_H
#define ENGINE_MATERIAL_GRAPHIC_COMPONENT_H

#include "FixedVector.h"
#include "GraphicComponent.h"
#include "Texture.h"

namespace engine {

class MaterialGraphicComponent_Template;

// Shows a material on a rectangle, or on a shape of the texture's atlas
class MaterialGraphicComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x72B61FC5;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    // Which part of the shape is at the actor's position
    enum Anchor {
        Anchor_TopLeft,
        Anchor_Center,
        Anchor_Left,
        Anchor_Right,
        Anchor_Top,
        Anchor_TopRight,
        Anchor_Bottom,
        Anchor_BottomLeft,
        Anchor_BottomRight,
        Anchor_Custom
    };

    MaterialGraphicComponent();
    virtual ~MaterialGraphicComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void Unload();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void SetMaterial(const Material& x);

    void SetTexturePath(const Path& x);
    void SetTexture(Texture* x);
    void SetTexture(u32 index, const TextureReference& x) { m_mesh.GetMaterial(0).SetTexture(index, x); }
    Texture* GetTexture() const;
    Material* GetMaterial() { return m_mesh.GetFirstMaterial(); }
    void SetExtraAngles(f32 x, f32 y);
    f32 GetAngleX() const { return m_angleX; }
    f32 GetAngleY() const { return m_angleY; }
    u32 GetAnchor() const { return m_anchor; }
    void SetAnchor(u32 x)
    {
        m_anchor = x;
        UpdateTransform();
    }
    const Vec2& GetCustomAnchor() const { return m_customAnchor; }
    void SetCustomAnchor(const Vec2& x)
    {
        m_customAnchor = x;
        m_anchor = Anchor_Custom;
        UpdateTransform();
    }

protected:
    // What is needed to move the points of the mesh in a wave
    struct Wave {
        Wave(u32 count)
        {
            m_vertices.Reserve(count);
            m_positions.Reserve(count);
            m_factors.Reserve(count);
            m_phases.Reserve(count);
        }

        Vector<MeshVertex> m_vertices;
        Vector<Vec3> m_positions;
        Vector<f32> m_factors;
        Vector<f32> m_phases;
    };

    const MaterialGraphicComponent_Template* GetTemplate() const;
    void CreateShape();
    void RecreateShape();
    void DestroyShape();
    void CreateRectangle();
    void CreateShape(const TextureAtlas* atlas);
    void CreateLine(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape);
    void CreatePolygon(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape, u32 count);
    void CreateTriangles(const TextureAtlas* atlas, const ShapeDetail* detail, const TextureAtlas::Shape* shape, u32 count);
    void CreateVertices(const ShapeDetail* detail, const TextureAtlas::Shape& shape, const Vector<Vec2>& positions, bbool hasWave);
    bbool HasWave(const ShapeDetail* detail) const;
    Vec2 GetAnchorOffset(const Vec2& size, u32 anchor) const;
    void UpdateBounds();
    void UpdateTransform();
    void UpdateWave();

    SerializedMaterial m_material;
    Vec2 m_customAnchor;
    u32 m_atlasIndex : 8;
    u32 m_anchor : 4;
    u32 m_oldAnchor : 4;
    u32 m_isVisible : 1;
    u32 m_transformChanged : 1;
    Vec3 m_waveSize;
    f32 m_waveSpeed;
    f32 m_angleX;
    f32 m_angleY;
    Vec2 m_extraAngles;
    BoundedMesh m_mesh;
    Vec2 m_size;
    Vec3 m_anchorOffset;
    Vec3 m_lastScale;
    Wave* m_wave;
};

class MaterialGraphicComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0xF9BE082F;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    MaterialGraphicComponent_Template();
    virtual ~MaterialGraphicComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaterialGraphicComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) MaterialGraphicComponent; }
    virtual u32 GetComponentId() const { return MaterialGraphicComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    const Color& GetColor() const { return m_color; }

protected:
    SerializedMaterial m_material;
    Color m_color;
    f32 m_unk2EC;
};

inline const MaterialGraphicComponent_Template* MaterialGraphicComponent::GetTemplate() const
{
    return static_cast<const MaterialGraphicComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_MATERIAL_GRAPHIC_COMPONENT_H

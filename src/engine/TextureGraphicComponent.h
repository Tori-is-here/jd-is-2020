#ifndef ENGINE_TEXTURE_GRAPHIC_COMPONENT_H
#define ENGINE_TEXTURE_GRAPHIC_COMPONENT_H

#include "GraphicComponent.h"
#include "Quad.h"

namespace engine {

class TextureGraphicComponent_Template;

// Shows a rectangle with a texture, which can turn around all axes
class TextureGraphicComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x7B48A9AE;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    // Which part of the picture is at the actor's position
    enum Anchor {
        Anchor_TopLeft,
        Anchor_Center,
        Anchor_Left,
        Anchor_Right,
        Anchor_Top,
        Anchor_TopRight,
        Anchor_Bottom,
        Anchor_BottomLeft,
        Anchor_BottomRight
    };

    TextureGraphicComponent();
    virtual ~TextureGraphicComponent();

    static TextureGraphicComponent* New() NEVER_INLINE;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void Unload();
    virtual void Unk8C();

    void SetTexturePath(const Path& x);
    // Shows this shape of the texture's atlas. Returns whether there is one
    bbool SetShape(s32 index);
    void SetMaterial(const Material& x);

private:
    const TextureGraphicComponent_Template* GetTemplate() const;
    const Path& GetTexturePath() const { return m_material.GetTexturePath(0).Get(); }
    Vec2 GetAnchorOffset(const Vec2& size) const;
    inline void UpdatePlace();
    void UpdateBounds();

    SerializedMaterial m_material;
    Material m_shownMaterial;  // this one or the one of the template
    u32 m_atlasIndex;
    Quad m_quad;
    ScreenPicture m_picture;
    Vec3 m_rotation;
    u32 m_anchor;
    bbool m_isVisible;
};

class TextureGraphicComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0x9CAE4325;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    TextureGraphicComponent_Template();
    virtual ~TextureGraphicComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) TextureGraphicComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) TextureGraphicComponent; }
    virtual u32 GetComponentId() const { return TextureGraphicComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    const SerializedMaterial& GetMaterial() const { return m_material; }
    const Color& GetColor() const { return m_color; }
    const Vec3& GetRotation() const { return m_rotation; }
    Vec3 GetRotationSpeed() const { return m_rotationSpeed; }
    const Vec2& GetSize() const { return m_size; }
    f32 GetDepth() const { return m_depth; }
    u32 GetUnk168() const { return m_unk168; }

private:
    SerializedMaterial m_material;
    Color m_color;
    Vec3 m_rotation;
    Vec3 m_rotationSpeed;  // for a second
    Vec2 m_size;
    f32 m_depth;  // is added to the one of the actor
};

inline TextureGraphicComponent* TextureGraphicComponent::New() { return new (MemoryId_Serializer) TextureGraphicComponent; }

inline const TextureGraphicComponent_Template* TextureGraphicComponent::GetTemplate() const
{
    return static_cast<const TextureGraphicComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_TEXTURE_GRAPHIC_COMPONENT_H

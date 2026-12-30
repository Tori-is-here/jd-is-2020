#ifndef ENGINE_GRAPHIC_COMPONENT_H
#define ENGINE_GRAPHIC_COMPONENT_H

#include "Aabb.h"
#include "ActorComponent.h"
#include "Material.h"
#include "Mesh.h"

namespace engine {

class GraphicComponent_Template;

// Shows a picture
class GraphicComponent : public ActorComponent {
public:
    static const u32 c_id = 0x804757FE;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    GraphicComponent();
    virtual ~GraphicComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 0; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Load(u32 mode);
    virtual void Stop();
    virtual void OnReload();
    virtual void Unload();
    virtual void ReceiveEvent(GameEvent* event);
    virtual Aabb GetBounds() const;
    virtual Vec2 GetOffset() const;

    f32 GetAlpha() const { return m_alpha * m_parameters.m_color.GetAlpha(); }
    const Color& GetColor() const { return m_parameters.m_color; }
    void SetColor(const Color& x)
    {
        m_parameters.m_color = x;
        m_alphaChanged = 1;
    }
    bbool HasAlphaChanged() const { return m_alphaChanged; }
    void ClearAlphaChanged() { m_alphaChanged = 0; }
    void SetAlpha(f32 x)
    {
        m_alpha = x;
        m_alphaChanged = 1;
    }

protected:
    // A dark strip on the ground below the actor
    struct Shadow {
        static const u32 c_segmentCount = 4;
        static const u32 c_vertexCount = 2 * (c_segmentCount + 1);

        Mesh m_mesh;
        MeshVertex m_vertices[c_vertexCount];
        Vec3 m_points[c_segmentCount + 1];
        u32 m_firstPoint;
        u32 m_lastPoint;
        bbool m_isVisible;
        f32 m_alpha;
        f32 m_scale;
    };

    // What was found below the actor
    struct Contact {
        Contact() : m_unk0(0), m_unk4(0), m_unk8(-1), m_unkC(-1), m_unk10(-1.0f, -1.0f) {}

        u32 m_unk0;
        u32 m_unk4;
        s32 m_unk8;
        s32 m_unkC;
        Vec2 m_unk10;
    };

    struct ContactList {
        static const u32 c_capacity = 15;

        ContactList() : m_size(0) {}

        Contact m_contacts[c_capacity];
        u32 m_size;
    };

    const GraphicComponent_Template* GetTemplate() const;
    void ResetAlpha();
    void UpdateFade(f32 time);
    void UpdateShadow(f32 unk, f32 angle);
    void MoveShadow(const Vec2& offset);
    void FindGround(const Vec2& offset);
    void CreateShadow();
    void DestroyShadowBuffers();
    void BuildShadow();
    void DrawShadow(void* view);
    Vec2 GetShadowSize() const;

    u32 m_blendMode;
    u32 m_unk14;
    f32 m_alpha;
    f32 m_startAlpha;
    f32 m_endAlpha;
    f32 m_fadeDuration;
    f32 m_fadeTime;  // that is left
    u32 m_disableAfterFade : 1;
    u32 m_removeAfterFade : 1;
    u32 m_shadowFollows : 1;
    u32 m_shadowHasNoOffset : 1;
    u32 m_hasShadow : 1;
    u32 m_alphaChanged : 1;
    s32 m_unk30;
    s32 m_unk34;
    s32 m_unk38;
    PrimitiveParameters m_parameters;
    u32 m_unk60;
    Shadow* m_shadow;
};

class GraphicComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x71471FD2;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    GraphicComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) GraphicComponent; }
    virtual u32 GetComponentId() const { return GraphicComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~GraphicComponent_Template() {}

    const Aabb& GetBounds() const { return m_bounds; }
    const Vec2& GetOffset() const { return m_offset; }
    f32 GetAngle() const { return m_angle; }

    SerializedMaterial m_material;
    u32 m_unk13C;
    u32 m_blendMode;
    u32 m_unk144;
    Aabb m_bounds;
    bbool m_unk158;
    Vec2 m_offset;
    f32 m_angle;
    u32 m_unk168;
    u32 m_unk16C;
    Color m_unk170;
    s32 m_unk180;
    s32 m_unk184;
    bbool m_hasShadow;
    bbool m_turnShadow;
    Vec2 m_shadowSize;
    f32 m_shadowAlpha;
    f32 m_shadowDistance;
    Vec3 m_shadowOffset;
    f32 m_unk1AC;
};

inline const GraphicComponent_Template* GraphicComponent::GetTemplate() const
{
    return static_cast<const GraphicComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_GRAPHIC_COMPONENT_H

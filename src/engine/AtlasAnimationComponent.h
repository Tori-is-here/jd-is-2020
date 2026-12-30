#ifndef ENGINE_ATLAS_ANIMATION_COMPONENT_H
#define ENGINE_ATLAS_ANIMATION_COMPONENT_H

#include "GraphicComponent.h"
#include "QuadList.h"

namespace engine {

class AtlasAnimationComponent_Template;

// Shows the frames of a texture one after another
class AtlasAnimationComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x0E4F9BE2;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    AtlasAnimationComponent();
    virtual ~AtlasAnimationComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AtlasAnimationComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* view);
    virtual void Load(u32 mode);

private:
    const AtlasAnimationComponent_Template* GetTemplate() const;
    void UpdateCorners();
    void UpdateFrame(f32 time);
    void UpdateBounds();

    QuadList m_quads;
    Vec2 m_corners[4];
    u32 m_frame;
    u32 m_frameCount;
    f32 m_time;  // since the frame began
};

class AtlasAnimationComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0x90B7EDA3;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    AtlasAnimationComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AtlasAnimationComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) AtlasAnimationComponent; }
    virtual u32 GetComponentId() const { return AtlasAnimationComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~AtlasAnimationComponent_Template() {}

    const SerializedMaterial& GetMaterial() const { return m_atlas; }
    f32 GetWidth() const { return m_width; }
    f32 GetHeight() const { return m_height; }
    f32 GetFrameRate() const { return m_frameRate; }

private:
    SerializedMaterial m_atlas;
    f32 m_width;
    f32 m_height;
    f32 m_frameRate;
};

inline const AtlasAnimationComponent_Template* AtlasAnimationComponent::GetTemplate() const
{
    return static_cast<const AtlasAnimationComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_ATLAS_ANIMATION_COMPONENT_H

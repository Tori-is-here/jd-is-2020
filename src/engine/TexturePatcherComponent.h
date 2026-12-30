#ifndef ENGINE_TEXTURE_PATCHER_COMPONENT_H
#define ENGINE_TEXTURE_PATCHER_COMPONENT_H

#include "ActorComponent.h"
#include "TextureReference.h"

namespace engine {

// Replaces textures of the picture or the model of the actor as soon as they
// are loaded
class TexturePatcherComponent : public ActorComponent {
public:
    static const u32 c_id = 0x6F328BC1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    TexturePatcherComponent();
    virtual ~TexturePatcherComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) TexturePatcherComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Unk88();

private:
    TextureReference Replace(const Path& path, u32 index);

    // The number is the texture's index in the material
    Path m_path0;
    Path m_path4;
    Path m_path6;
    Path m_path7;
    TextureReference m_texture0;
    TextureReference m_texture4;
    TextureReference m_texture6;
    TextureReference m_texture7;
};

class TexturePatcherComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x64ED9E36;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    TexturePatcherComponent_Template() {}
    virtual ~TexturePatcherComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) TexturePatcherComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) TexturePatcherComponent; }
    virtual u32 GetComponentId() const { return TexturePatcherComponent::c_id; }
};

}  // namespace engine

#endif  // ENGINE_TEXTURE_PATCHER_COMPONENT_H

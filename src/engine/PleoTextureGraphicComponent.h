#ifndef ENGINE_PLEO_TEXTURE_GRAPHIC_COMPONENT_H
#define ENGINE_PLEO_TEXTURE_GRAPHIC_COMPONENT_H

#include "MaterialGraphicComponent.h"
#include "SceneChannel.h"

namespace engine {

class PleoTextureGraphicComponent_Template;

// Shows the video of a PleoComponent
class PleoTextureGraphicComponent : public MaterialGraphicComponent, public SceneChannelUser {
public:
    static const u32 c_id = 0x0579E81B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicComponent::IsClassId(id);
    }

    PleoTextureGraphicComponent();
    virtual ~PleoTextureGraphicComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) PleoTextureGraphicComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Stop();
    virtual void Unk64();
    virtual void Unk68();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void SetMaterial(const Material& x);

    virtual bbool Unk0C() { return 0; }
    virtual bbool Unk10() { return 1; }
    virtual bbool Unk18() { return 1; }
    virtual bbool Unk20() { return 1; }
    virtual void AddUser();
    virtual void RemoveUser();

    u32 GetChannel() const;

private:
    const PleoTextureGraphicComponent_Template* GetTemplate() const
    {
        return reinterpret_cast<const PleoTextureGraphicComponent_Template*>(m_template);
    }
    bbool IsChannel(const u32& x) const
    {
        u32 channel = GetChannel();
        return channel == x;
    }
    void Register();
    void Unregister();
    u32 GetChannelFlag() const;

    u32 m_scene;
    u32 m_channelFlag;
    u32 m_userCount;
    String8 m_channel;  // instead of the one of the template
};

class PleoTextureGraphicComponent_Template : public MaterialGraphicComponent_Template {
public:
    static const u32 c_id = 0x2949932E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicComponent_Template::IsClassId(id);
    }

    PleoTextureGraphicComponent_Template();
    virtual ~PleoTextureGraphicComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) PleoTextureGraphicComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) PleoTextureGraphicComponent; }
    virtual u32 GetComponentId() const { return PleoTextureGraphicComponent::c_id; }

    u32 GetChannel() const { return StringId(m_channel).Get(); }

    String8 m_channel;
    bbool m_isShownWhenActive;
    bbool m_usesSceneChannel;
};

}  // namespace engine

#endif  // ENGINE_PLEO_TEXTURE_GRAPHIC_COMPONENT_H

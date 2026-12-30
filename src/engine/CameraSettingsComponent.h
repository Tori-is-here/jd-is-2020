#ifndef ENGINE_CAMERA_SETTINGS_COMPONENT_H
#define ENGINE_CAMERA_SETTINGS_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

class CameraSettingsComponent_Template;
class View;

// Changes settings of the cameras that show the actor, little by little or at
// once. The class's name is a guess
class CameraSettingsComponent : public ActorComponent {
public:
    static const u32 c_id = 0x6F948B10;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    CameraSettingsComponent();
    virtual ~CameraSettingsComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraSettingsComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 0; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);

private:
    const CameraSettingsComponent_Template* GetTemplate() const;
    void Apply(View* view);

    // Those that aren't above 0 are not used. The ones to set are used once
    f32 m_unk0;
    f32 m_unk0ToSet;
    f32 m_unk4;
    f32 m_unk4ToSet;
    f32 m_unk8;
    f32 m_unk8ToSet;
    f32 m_speed;  // how much of the way to the new values it goes in a frame
};

class CameraSettingsComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x51381046;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    CameraSettingsComponent_Template();
    virtual ~CameraSettingsComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraSettingsComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) CameraSettingsComponent; }
    virtual u32 GetComponentId() const { return CameraSettingsComponent::c_id; }

    const StringId& GetSpeedInput() const { return m_speedInput; }
    const StringId& GetUnk0Input() const { return m_unk0Input; }
    const StringId& GetUnk4Input() const { return m_unk4Input; }
    const StringId& GetUnk8Input() const { return m_unk8Input; }

private:
    // The names of the actor's inputs
    StringId m_speedInput;
    StringId m_unk0Input;
    StringId m_unk4Input;
    StringId m_unk8Input;
};

inline const CameraSettingsComponent_Template* CameraSettingsComponent::GetTemplate() const
{
    return static_cast<const CameraSettingsComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_CAMERA_SETTINGS_COMPONENT_H

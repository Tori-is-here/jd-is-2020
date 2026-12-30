#ifndef ENGINE_MUSIC_CONTROLLER_COMPONENT_H
#define ENGINE_MUSIC_CONTROLLER_COMPONENT_H

#include "ActorComponent.h"
#include "ActorInput.h"

namespace engine {

class MusicControllerComponent_Template;

// Changes the volume of music with the inputs of an actor
class MusicControllerComponent : public ActorComponent {
public:
    static const u32 c_id = 0x79294A22;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    MusicControllerComponent();
    virtual ~MusicControllerComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Update(f32 time);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);

    static MusicControllerComponent* New() NEVER_INLINE;

private:
    const MusicControllerComponent_Template* GetTemplate() const
    {
        return reinterpret_cast<const MusicControllerComponent_Template*>(m_template);
    }
    void SetInput(StringId name, f32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_float = value;
                break;
            }
        }
    }
    void SetInput(StringId name, u32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == name.Get())
            {
                input.m_uint = value;
                break;
            }
        }
    }

    InputFunction m_volume;
    u32 m_music;  // -1 if there is none
    Vector<ActorInput> m_inputs;
    bbool m_isChanged;  // since the volume was given to the music
};

inline MusicControllerComponent* MusicControllerComponent::New()
{
    return new (MemoryId_Serializer) MusicControllerComponent;
}

class MusicControllerComponent_Template : public ActorComponentTemplate {
public:
    InputFunction m_volume;
    u32 m_music;
    Vector<ActorInput::Description> m_inputs;
};

}  // namespace engine

#endif  // ENGINE_MUSIC_CONTROLLER_COMPONENT_H

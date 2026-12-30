#ifndef ENGINE_PARTICLE_GENERATOR_COMPONENT_H
#define ENGINE_PARTICLE_GENERATOR_COMPONENT_H

#include "ActorInput.h"
#include "GraphicComponent.h"
#include "ParticleGenerator.h"

namespace engine {

class ParticleGeneratorComponent_Template;

// Makes particles at the position of an actor
class ParticleGeneratorComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x60A3B68B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    ParticleGeneratorComponent();
    virtual ~ParticleGeneratorComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual bbool Unk3C();
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void Unk64();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk8C();

    static ParticleGeneratorComponent* New() NEVER_INLINE;

private:
    const ParticleGeneratorComponent_Template* GetTemplate() const;
    void UpdateBounds();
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

    f32 m_unk68;
    ParticleGenerator m_generator;
    f32 m_maxFrequency;
    f32 m_frequencyStep;  // that is added in each frame
    bbool m_isStopping;
    bbool m_isBackward;
    Vector<ActorInput> m_inputs;
    u32 m_unkD20;
};

inline ParticleGeneratorComponent* ParticleGeneratorComponent::New()
{
    return new (MemoryId_Serializer) ParticleGeneratorComponent;
}

class ParticleGeneratorComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0xEF03E2F5;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    ParticleGeneratorComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) ParticleGeneratorComponent; }
    virtual u32 GetComponentId() const { return ParticleGeneratorComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~ParticleGeneratorComponent_Template() {}

    static ParticleGeneratorComponent_Template* New() NEVER_INLINE;

    ParticleGenerator_Template m_generator;
    SerializedMaterial m_material;
    f32 m_unkC84;
    f32 m_unkC88;
    bbool m_startsRunning;
    // How inputs change values of the generator
    InputFunction m_frequencyInput;
    InputFunction m_countInput;
    InputFunction m_unkCC8;
    Vector<ActorInput::Description> m_inputs;
};

inline ParticleGeneratorComponent_Template* ParticleGeneratorComponent_Template::New()
{
    return new (MemoryId_Serializer) ParticleGeneratorComponent_Template;
}

inline const ParticleGeneratorComponent_Template* ParticleGeneratorComponent::GetTemplate() const
{
    return static_cast<const ParticleGeneratorComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_PARTICLE_GENERATOR_COMPONENT_H

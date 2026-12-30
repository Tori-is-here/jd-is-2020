#ifndef ENGINE_FX_BANK_COMPONENT_H
#define ENGINE_FX_BANK_COMPONENT_H

#include "ActorInput.h"
#include "FxDescriptor.h"
#include "GraphicComponent.h"
#include "Map.h"
#include "ParticleGenerator.h"

namespace engine {

class AnimLightComponent;
class FxBankComponent_Template;

// Shows particle effects. Those that are shown have handles
class FxBankComponent : public GraphicComponent {
public:
    static const u32 c_id = 0x966B519D;
    static const u32 c_invalid = -1;

    // Where an effect is
    enum Place {
        Place_Actor,
        Place_Foot,
        Place_Bone,
        Place_Position,  // but at the depth of the actor
        Place_PositionAndDepth
    };

    enum State {
        State_None,
        State_Playing,
        State_Stopping
    };

    // How to show an effect
    struct Settings {
        u32 m_bone;                           // or -1
        ParticleParameters::Mode m_angleMode;  // for the angle of the bone
        bbool m_isAtFoot;
        bbool m_usesSpeed;
        bbool m_usesAngle;
        bbool m_usesAlpha;
        f32 m_startTime;                      // 1 if it is negative
        u32 m_owner;                          // whose effects to use instead of this one's, or 0
        bbool m_hasOwnMaterial;
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    FxBankComponent() NEVER_INLINE;
    virtual ~FxBankComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FxBankComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const;
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);
    virtual void Unk74();
    virtual void ReceiveEvent(GameEvent* event);

    u32 Play(const StringId& name, const Settings& settings);
    // Can leave out the effects that end by themselves
    void Stop(u32 handle, bbool onlyInfinite);
    void StopNow(u32 handle);
    ParticleGenerator* GetGenerator(u32 handle);
    void SetPosition(u32 handle, const Vec3& position, u32 place);
    void SetBone(u32 handle, u32 bone);
    bbool IsPlaying(u32 handle);

private:
    // An effect that is shown
    struct Playing {
        Playing() : m_generator(NULL), m_place(Place_Actor), m_poolIndex(-1), m_material(NULL), m_handle(0xFF) { Reset(); }

        void Reset();
        void Stop(bbool onlyInfinite);
        bbool IsActive() const;

        ParticleGenerator* m_generator;
        FxDescriptorReference* m_descriptor;
        State m_state;
        bbool m_isAtFoot;
        bbool m_usesSpeed;
        bbool m_usesAngle;
        bbool m_usesAlpha;
        f32 m_angle;
        u32 m_bone;
        ParticleParameters::Mode m_angleMode;
        Vec3 m_position;
        f32 m_delay;  // that is left
        StringId m_name;
        u32 m_place;  // a Place
        s32 m_poolIndex;
        bbool m_hasOwnMaterial;
        Material* m_material;
        f32 m_alpha;
        u32 m_handle;
    };

    // What a handle refers to. The lower half of a handle is the index of the slot
    struct Slot {
        static const u16 c_free = 0xFFFF;

        u16 m_generation;
        u16 m_index;
    };

    const FxBankComponent_Template* GetTemplate() const;
    void Clear();
    void Remove(Playing* playing);
    u32 AddHandle(u32 index);
    void RemoveHandle(u32& handle);
    void SetHandle(u32 handle, u32 index);
    u32 FindIndex(u32 handle) const
    {
        u32 i = handle & 0xFFFF;
        if (i < m_slots.size())
        {
            const Slot& slot = m_slots[i];
            if (slot.m_generation == handle >> 16 && slot.m_index < m_playing.size())
                return slot.m_index;
        }
        return c_invalid;
    }
    void Update(Playing* playing, f32 time);
    void UpdatePlace(Playing* playing);
    void UpdateInputs(Playing* playing, f32 time);
    void UpdateBounds(Playing* playing);

    void SetInput(const StringId& name, f32 value)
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
    void SetInput(u32 id, f32 value)
    {
        for (u32 i = 0; i < m_inputs.size(); ++i)
        {
            ActorInput& input = m_inputs[i];
            if (input.m_name.Get() == id)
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

    struct UnkB0 {
        virtual void Unk08();
        virtual void Unk0C();
    };

    u16 m_nextGeneration;
    Vector<Playing> m_playing;
    AnimLightComponent* m_animation;
    PhysComponent* m_phys;
    Vector<Slot> m_slots;
    Map<StringId, s32> m_indices;
    Vector<FxDescriptorReference> m_descriptors;
    UnkB0* m_unkB0;
    Vector<ActorInput> m_inputs;
    Map<StringId, FxDescriptorReference*> m_otherDescriptors;  // of other owners
};

class FxBankComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0x00C61D05;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    static FxBankComponent_Template* New() NEVER_INLINE;

    FxBankComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) FxBankComponent; }
    virtual u32 GetComponentId() const { return FxBankComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~FxBankComponent_Template() {}

    u32 m_maxCount;
    Vector<FxDescriptor> m_descriptors;
    Vector<ActorInput::Description> m_inputs;
    bbool m_checksVisibility;
    Map<StringId, SerializedMaterial*> m_materials;
};

inline FxBankComponent_Template* FxBankComponent_Template::New() { return new (MemoryId_Serializer) FxBankComponent_Template; }

inline const FxBankComponent_Template* FxBankComponent::GetTemplate() const
{
    return static_cast<const FxBankComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_FX_BANK_COMPONENT_H

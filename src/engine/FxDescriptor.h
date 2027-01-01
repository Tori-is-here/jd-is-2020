#ifndef ENGINE_FX_DESCRIPTOR_H
#define ENGINE_FX_DESCRIPTOR_H

#include "ActorInput.h"
#include "FloatMath.h"
#include "Material.h"
#include "ParticleGenerator.h"
#include "StringId.h"

namespace engine {

// An effect that has a name
class FxDescriptor {
public:
    static const char* GetTypeName();

    FxDescriptor();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    StringId m_name;
    ParticleGenerator_Template m_generator;
    SerializedMaterial m_material;
    Angle m_angle;
    f32 m_minDelay;
    f32 m_maxDelay;
    // How inputs change values of the generator
    InputFunction m_frequencyInput;
    InputFunction m_countInput;
    InputFunction m_unkB1C;
    InputFunction m_speedInput;
    InputFunction m_unkB54;
    InputFunction m_unkB70;
    InputFunction m_unkB8C;
    InputFunction m_alphaInput;
};

// Refers to an effect, which can be replaced
class FxDescriptorReference {
public:
    FxDescriptorReference();
    ~FxDescriptorReference();

    void Set(FxDescriptor* x);
    void Reset();
    FxDescriptor* Get() const { return m_descriptor; }
    FxDescriptor* operator->() const { return m_descriptor; }

private:
    FxDescriptor* m_descriptor;
};

}  // namespace engine

#endif  // ENGINE_FX_DESCRIPTOR_H

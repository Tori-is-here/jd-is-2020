#include "ParticleGeneratorComponent.h"

#include "Actor.h"
#include "FloatMath.h"
#include "GameEvent.h"
#include "Serializer.h"

namespace engine {

static inline f32 Invert(f32 x) { return 1.0f / x; }

void ParticleGeneratorComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ParticleGeneratorComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

ParticleGeneratorComponent::ParticleGeneratorComponent() :
    m_unk68(1.0f), m_maxFrequency(0.0f), m_frequencyStep(0.0f), m_isStopping(0), m_isBackward(0), m_unkD20(0)
{
}

ParticleGeneratorComponent::~ParticleGeneratorComponent() {}

void ParticleGeneratorComponent::Unk64() { m_generator.m_parameters.m_depth = m_actor->GetDepth(); }

void ParticleGeneratorComponent::Draw(void* views)
{
    if (m_generator.m_parameters.m_period > 0.0f)
    {
        f32 alpha = m_alpha;
        m_generator.m_alpha = alpha;
        m_generator.m_primitive = m_parameters;
        m_generator.Draw(this, views);
    }
}

bbool ParticleGeneratorComponent::Unk3C() { return m_generator.IsActive(); }

inline void ParticleGeneratorComponent::UpdateBounds()
{
    if (m_generator.m_isInWorld)
        m_actor->AddToBounds(m_generator.m_parameters.GetBounds());
    else
    {
        FloatPair min = m_generator.m_parameters.GetBounds().GetMin().Load();
        FloatPair max = m_generator.m_parameters.GetBounds().GetMax().Load();
        FloatPair scale = m_actor->GetScale().Load();
        min = Multiply2(min, scale);
        max = Multiply2(max, scale);
        Aabb bounds;
        bounds.SetCorners(max, min);
        bounds.Move(m_actor->GetPosition2());
        m_actor->AddToBounds(bounds);
    }
}

void ParticleGeneratorComponent::Update(f32 time)
{
    m_generator.SetFlipped(m_actor->IsFlipped());
    f32 frequency = Invert(m_generator.m_parameters.m_period);
    if (!GetTemplate()->m_frequencyInput.IsUsed())
    {
        frequency += m_frequencyStep;
        m_generator.m_parameters.m_period = Invert(Min(frequency, m_maxFrequency));
    }
    else
    {
        frequency = GetTemplate()->m_frequencyInput.Get(m_inputs, frequency, time);
        m_generator.m_parameters.m_period = frequency ? 1.0f / frequency : 0.0f;
    }
    const InputFunction& countInput = GetTemplate()->m_countInput;
    if (countInput.IsUsed())
        m_generator.m_parameters.m_count = u32(countInput.Get(m_inputs, m_generator.m_parameters.m_count, time));
    const InputFunction& unkCC8 = GetTemplate()->m_unkCC8;
    if (unkCC8.IsUsed())
        m_generator.m_unk18 = u32(unkCC8.Get(m_inputs, m_generator.m_unk18, time));
    if (frequency > 0.0f)
    {
        m_generator.m_parameters.SetPosition(m_actor->GetPosition());
        m_generator.m_parameters.SetAngle(Angle(m_actor->GetAngle()));
        Vec2 direction = Rotate(Vec2::c_right, m_actor->GetAngle());
        if (m_isBackward)
            direction *= -1.0f;
        m_generator.m_parameters.SetDirection(Vec3(direction.m_x, direction.m_y, 0.0f));
        m_generator.Update(time, m_isStopping);
    }
    UpdateBounds();
}

void ParticleGeneratorComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    Vec3 direction;
    SinCos(direction.m_x, direction.m_y, m_actor->GetAngle());
    direction.m_z = 0.0f;
    m_generator.SetTemplate(&GetTemplate()->m_generator);
    m_generator.SetMaterial(GetTemplate()->m_material);
    ParticleParameters& parameters = m_generator.m_parameters;
    m_maxFrequency = Invert(parameters.m_period);
    parameters.SetDirection(direction);
    m_generator.SetCapacity(m_generator.m_parameters.m_capacity);
    if (GetTemplate()->m_startsRunning)
        m_isStopping = 0;
    else
        m_isStopping = 1;
    m_actor->AddListener(EventTrigger::c_id, this);
    m_actor->AddListener(EventDie::c_id, this);
    m_actor->AddListener(EventUnk42BB4EF3::c_id, this);
    m_actor->AddListener(EventSetFloatInput::c_id, this);
    m_actor->AddListener(EventSetUintInput::c_id, this);
    m_inputs.resize(GetTemplate()->m_inputs.size());
    u32 count = m_inputs.size();
    for (u32 i = 0; i < count; ++i)
    {
        const ParticleGeneratorComponent_Template* source = GetTemplate();
        ActorInput& input = m_inputs[i];
        const ActorInput::Description& description = source->m_inputs[i];
        input.Init(description);
    }
    UpdateBounds();
}

void ParticleGeneratorComponent::Unk8C() { m_generator.InitAnimations(); }

void ParticleGeneratorComponent::ReceiveEvent(GameEvent* event)
{
    GraphicComponent::ReceiveEvent(event);
    if (EventTrigger* trigger = DynamicCast<EventTrigger>(event, EventTrigger::c_id))
    {
        if (trigger->IsStart())
            m_isStopping = 0;
        else
            m_isStopping = 1;
    }
    else if (event->IsClass(EventDie::c_id))
        m_isStopping = 1;
    else if (event->IsClass(EventUnk42BB4EF3::c_id))
        m_generator.Reset();
    else if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
        SetInput(input->GetName(), input->GetValue());
    else if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
        SetInput(input->GetName(), input->GetValue());
}

void ParticleGeneratorComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ParticleGeneratorComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_generator, flags);
    serializer.SerializeF32(NULL, m_unkC84);
    serializer.SerializeF32(NULL, m_unkC88);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeS32(NULL, m_startsRunning);
    SerializeVector(serializer, m_inputs, flags);
    SerializeMember(serializer, m_frequencyInput, flags);
    SerializeMember(serializer, m_countInput, flags);
    SerializeMember(serializer, m_unkCC8, flags);
}

ParticleGeneratorComponent_Template::ParticleGeneratorComponent_Template() :
    m_unkC84(1.0f), m_unkC88(1.0f), m_startsRunning(1)
{
}

bbool ParticleGeneratorComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    m_material.Load(m_actorTemplate->GetResourceSet());
    m_generator.LoadTexture(m_actorTemplate->GetResourceSet());
    return result;
}

void ParticleGeneratorComponent_Template::Unload(bbool unk)
{
    GraphicComponent_Template::Unload(unk);
    m_material.Unload(m_actorTemplate->GetResourceSet());
}

}  // namespace engine

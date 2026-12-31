#include "FxBankComponent.h"

#include "Actor.h"
#include "AnimLightComponent.h"
#include "Engine.h"
#include "FeedbackFXManager.h"
#include "FxControllerComponent.h"
#include "Random.h"
#include "Serializer.h"

namespace engine {

static inline f32 Invert(f32 x) { return 1.0f / x; }

static u32 s_maxCount = 250;
static f32 s_minDelay = 0.0f;

void FxBankComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FxBankComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeVector(serializer, m_descriptors, flags);
    SerializeVector(serializer, m_inputs, flags);
    serializer.SerializeS32(NULL, m_checksVisibility);
    serializer.SerializeU32(NULL, m_maxCount);
}

FxBankComponent_Template::FxBankComponent_Template() : m_maxCount(20), m_checksVisibility(0) {}

bbool FxBankComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    m_maxCount = GetSmaller(s_maxCount, m_maxCount);
    for (u32 i = 0; i < m_descriptors.size(); ++i)
    {
        m_descriptors[i].m_material.Load(m_actorTemplate->GetResourceSet());
        m_descriptors[i].m_generator.LoadTexture(m_actorTemplate->GetResourceSet());
        FxDescriptor& descriptor = m_descriptors[i];
        m_materials[descriptor.m_name] = &descriptor.m_material;
    }
    FXControllerComponent_Template* controller = m_actorTemplate->GetComponentTemplate<FXControllerComponent_Template>();
    if (controller)
    {
        Vector<FxDescriptor*> descriptors;
        g_engine.m_feedbackFX->FindDescriptors(controller->GetFeedbackNames(), descriptors);
        u32 i = 0;
        if (descriptors.size())
        {
            for (; i < descriptors.size(); ++i)
            {
                FxDescriptor* descriptor = descriptors[i];
                SerializedMaterial* material = &descriptor->m_material;
                if (m_materials.Find(descriptor->m_name) == m_materials.GetEnd())
                {
                    material->AddTextures(m_actorTemplate->GetResourceSet());
                    m_materials[descriptors[i]->m_name] = material;
                }
            }
        }
    }
    return result;
}

void FxBankComponent_Template::Unload(bbool unk)
{
    for (u32 i = 0; i < m_descriptors.size(); ++i)
        m_descriptors[i].m_material.Unload(m_actorTemplate->GetResourceSet());
    FXControllerComponent_Template* controller = m_actorTemplate->GetComponentTemplate<FXControllerComponent_Template>();
    if (controller)
        g_engine.m_feedbackFX->ReleaseDescriptors(controller->GetFeedbackNames());
    m_materials.clear();
    GraphicComponent_Template::Unload(unk);
}

void FxBankComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FxBankComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.BeginCondition(flags, Serializer::Condition_Unk200);
    serializer.EndCondition();
}

FxBankComponent::FxBankComponent() : m_nextGeneration(0), m_animation(NULL), m_phys(NULL), m_unkB0(NULL) {}

FxBankComponent::~FxBankComponent() { Clear(); }

void FxBankComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    m_animation = m_actor->GetComponent<AnimLightComponent>();
    m_phys = m_actor->GetComponent<PhysComponent>();
    m_inputs.resize(GetTemplate()->m_inputs.size());
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        const ActorInput::Description& description = GetTemplate()->m_inputs[i];
        input.Init(description);
    }
    u32 index = 0;
    m_descriptors.resize(GetTemplate()->m_descriptors.size());
    for (const FxDescriptor* i = GetTemplate()->m_descriptors.begin(); i != GetTemplate()->m_descriptors.end(); ++i)
    {
        m_descriptors[index].Set(const_cast<FxDescriptor*>(i));
        if (m_indices.Find(i->m_name) == m_indices.GetEnd())
            m_indices[i->m_name] = index;
        ++index;
    }
    m_actor->AddListener(EventSetFloatInput::c_id, this);
    m_actor->AddListener(EventSetUintInput::c_id, this);
}

bbool FxBankComponent::NeedsDraw() const
{
    for (u32 i = 0; i < m_playing.size(); ++i)
    {
        const ParticleGenerator* generator = m_playing[i].m_generator;
        if (generator && generator->IsActive())
            return 1;
    }
    return 0;
}

void FxBankComponent::Unk74()
{
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
    {
        Playing& playing = m_playing[i];
        if (playing.m_generator)
        {
            playing.Stop(0);
            Remove(&playing);
        }
    }
    m_playing.clear();
    g_engine.m_feedbackFX->ReleaseDescriptor(m_actor, NULL);
    m_otherDescriptors.clear();
}

void FxBankComponent::Remove(Playing* playing)
{
    if (!playing->m_hasOwnMaterial && playing->m_material)
        playing->m_material->RemoveTextures(m_actor->GetResources());
    RemoveHandle(playing->m_handle);
    playing->Reset();
}

void FxBankComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    if (m_unkB0)
        m_unkB0->Unk0C();
    SetInput(0x2F5AD237, f32(GetSystem()->GetSeconds()));  // "GameTime"
    Vector<Playing>::Iterator i = m_playing.begin();
    while (i != m_playing.end())
    {
        if (i->m_generator)
        {
            s32 mode = i->m_generator->m_parameters.m_unk1C8;
            if ((mode == 2 && i->m_state == State_Stopping) || (mode != 2 && !i->IsActive()))
            {
                Remove(&*i);
                *i = m_playing.back();
                m_playing.pop_back();
                if (i != m_playing.end())
                    SetHandle(i->m_handle, i - m_playing.begin());
            }
            else
            {
                Update(&*i, time);
                ++i;
            }
        }
    }
}

void FxBankComponent::Draw(void* views)
{
    Color color;
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
    {
        ParticleGenerator* generator = m_playing[i].m_generator;
        if (!generator)
            continue;
        if (GetTemplate()->m_checksVisibility)
        {
            const Vector<View*>& list = *static_cast<const Vector<View*>*>(views);
            bbool isVisible = m_playing[i].m_generator->HasStarted();
            for (u32 j = 0; j < list.size() && !isVisible; ++j)
            {
                isVisible |= list[j]->m_camera->IsVisible(Box(generator->m_parameters.GetBounds(), m_actor->GetDepth()));
            }
            if (!isVisible)
                continue;
        }
        color = generator->m_primitive.m_color;
        generator->m_primitive = m_parameters;
        generator->m_primitive.m_color = color;
        generator->m_parameters.m_unk900 = m_unk30;
        if (m_playing[i].m_usesAlpha)
            generator->m_alpha = m_alpha * m_playing[i].m_alpha;
        generator->m_color = m_parameters.m_color;
        generator->m_unkBF4 = m_unk38;
        generator->Draw(this, views);
    }
}

void FxBankComponent::Clear()
{
    for (Vector<FxDescriptorReference>::Iterator i = m_descriptors.begin(); i != m_descriptors.end(); ++i)
        i->Reset();
    m_descriptors.clear();
    m_indices.clear();
    u32 count = m_playing.size();
    for (u32 i = 0; i < count; ++i)
        Remove(&m_playing[i]);
    m_playing.clear();
    g_engine.m_feedbackFX->ReleaseDescriptor(m_actor, NULL);
}

u32 FxBankComponent::AddHandle(u32 index)
{
    u32 i = 0;
    u32 count = m_slots.size();
    if (count && count > 2 * m_playing.size())
    {
        u32 j = 0;
        while (j < count && m_slots[j].m_index != Slot::c_free)
            ++j;
        if (count)
            i = j;
    }
    else
    {
        m_slots.push_back();
        i = m_slots.size() - 1;
    }
    Slot& slot = m_slots[i];
    slot.m_index = index;
    slot.m_generation = m_nextGeneration;
    ++m_nextGeneration;
    return slot.m_generation << 16 | (i & 0xFFFF);
}

void FxBankComponent::RemoveHandle(u32& handle)
{
    u32 i = handle & 0xFFFF;
    if (i < m_slots.size())
    {
        Slot& slot = m_slots[i];
        if (handle >> 16 == slot.m_generation)
        {
            slot.m_index = Slot::c_free;
            u32 count = m_slots.size();
            while (count && m_slots[count - 1].m_index == Slot::c_free)
                --count;
            m_slots.resize(count);
        }
    }
    handle = c_invalid;
}

void FxBankComponent::SetHandle(u32 handle, u32 index)
{
    u32 i = handle & 0xFFFF;
    if (i < m_slots.size())
    {
        Slot& slot = m_slots[i];
        if (handle >> 16 == slot.m_generation)
            slot.m_index = index;
    }
}

u32 FxBankComponent::Play(const StringId& name, const Settings& settings)
{
    FxDescriptorReference* descriptor;
    if (settings.m_descriptor)
    {
        Map<StringId, FxDescriptorReference*>::Iterator i = m_otherDescriptors.Find(name);
        if (i != m_otherDescriptors.GetEnd())
            descriptor = i->m_second;
        else
        {
            descriptor = g_engine.m_feedbackFX->GetDescriptor(m_actor, settings.m_descriptor);
            if (descriptor)
                m_otherDescriptors[name] = descriptor;
        }
    }
    else
    {
        Map<StringId, s32>::Iterator i = m_indices.Find(name);
        if (i != m_indices.GetEnd())
            descriptor = &m_descriptors[i->m_second];
        else
            descriptor = NULL;
    }
    if (descriptor && m_playing.size() <= GetTemplate()->m_maxCount)
    {
        s32 poolIndex = 0;
        ParticleGenerator* generator = ParticleGenerator::Create(poolIndex);
        if (!generator)
            return c_invalid;
        generator->SetTemplate(&descriptor->Get()->m_generator);
        generator->SetMaterial(descriptor->Get()->m_material);
        Playing& playing = m_playing.push_new();
        if (settings.m_bone != -1)
            playing.m_place = Place_Bone;
        else if (settings.m_isAtFoot)
            playing.m_place = Place_Foot;
        else
            playing.m_place = Place_Actor;
        if (!settings.m_hasOwnMaterial)
            descriptor->Get()->m_material.AddTextures(m_actor->GetResources());
        playing.m_poolIndex = poolIndex;
        playing.m_hasOwnMaterial = settings.m_hasOwnMaterial;
        playing.m_material = settings.m_hasOwnMaterial ? NULL : &descriptor->Get()->m_material;
        playing.m_descriptor = descriptor;
        playing.m_generator = generator;
        playing.m_state = State_Playing;
        playing.m_isAtFoot = settings.m_isAtFoot;
        playing.m_usesSpeed = settings.m_usesSpeed;
        playing.m_usesAngle = settings.m_usesAngle;
        playing.m_usesAlpha = settings.m_usesAlpha;
        playing.m_generator->m_parameters.SetStartTime(settings.m_startTime);
        playing.m_bone = settings.m_bone;
        playing.m_angleMode = settings.m_angleMode;
        RandomGenerator& random = RandomGenerator::Get();
        playing.m_delay = random.GetFloat(descriptor->Get()->m_minDelay, descriptor->Get()->m_maxDelay);
        playing.m_name = name;
        u32 handle = AddHandle(m_playing.size() - 1);
        playing.m_handle = handle;
        UpdatePlace(&playing);
        return handle;
    }
    return c_invalid;
}

void FxBankComponent::Playing::Stop(bbool onlyInfinite)
{
    if (!m_generator)
        return;
    if (m_state == State_None)
        return;
    if (onlyInfinite && !m_generator->IsInfinite())
        return;
    m_state = State_Stopping;
    m_generator->Stop();
}

void FxBankComponent::Stop(u32 handle, bbool onlyInfinite)
{
    u32 i = FindIndex(handle);
    if (i != c_invalid)
        m_playing[i].Stop(onlyInfinite);
}

void FxBankComponent::StopNow(u32 handle)
{
    u32 i = FindIndex(handle);
    if (i == c_invalid)
        return;
    Playing& playing = m_playing[i];
    if (!playing.m_generator)
        return;
    if (playing.m_state == State_None)
        return;
    playing.m_state = State_Stopping;
    playing.m_generator->StopNow();
}

ParticleGenerator* FxBankComponent::GetGenerator(u32 handle)
{
    u32 i = FindIndex(handle);
    if (i != c_invalid)
    {
        Playing& playing = m_playing[i];
        if (playing.m_state != State_None)
            return playing.m_generator;
    }
    return NULL;
}

void FxBankComponent::SetPosition(u32 handle, const Vec3& position, u32 place)
{
    u32 i = FindIndex(handle);
    if (i == c_invalid)
        return;
    Playing& playing = m_playing[i];
    if (!playing.m_generator)
        return;
    if (playing.m_state == State_None)
        return;
    playing.m_position = position;
    playing.m_place = place;
}

void FxBankComponent::SetBone(u32 handle, u32 bone)
{
    u32 i = FindIndex(handle);
    if (i == c_invalid)
        return;
    Playing& playing = m_playing[i];
    if (!playing.m_generator)
        return;
    if (playing.m_state == State_None)
        return;
    playing.m_bone = bone;
    playing.m_place = Place_Bone;
}

bbool FxBankComponent::Playing::IsActive() const
{
    return m_generator && ((m_generator->m_madeCount == 0 && m_generator->m_isRunning) || m_generator->IsActive() || 0.0f != m_delay);
}

bbool FxBankComponent::IsPlaying(u32 handle)
{
    u32 i = FindIndex(handle);
    if (i != c_invalid)
        return m_playing[i].IsActive();
    return 0;
}

void FxBankComponent::ReceiveEvent(GameEvent* event)
{
    GraphicComponent::ReceiveEvent(event);
    if (event->IsClass(EventDie::c_id))
    {
        u32 i = 0;
        u32 count = m_playing.size();
        for (; i < count; ++i)
            m_playing[i].Stop(1);
    }
    else if (event->IsClass(EventReset::c_id))
    {
        u32 i = 0;
        u32 count = m_playing.size();
        for (; i < count; ++i)
            Remove(&m_playing[i]);
        m_playing.clear();
    }
    else if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
        SetInput(StringId(input->GetName()), input->GetValue());
    else if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
        SetInput(input->GetName(), input->GetValue());
}

void FxBankComponent::Update(Playing* playing, f32 time)
{
    if (0.0f == playing->m_delay)
    {
        SetInput(0x84838B9E, playing->m_generator->m_time);  // "EmitterTime"
        UpdatePlace(playing);
        UpdateInputs(playing, time);
        playing->m_generator->Update(time, playing->m_state == State_Stopping);
    }
    UpdateBounds(playing);
    playing->m_delay = LimitBelow(playing->m_delay - time, s_minDelay);
}

void FxBankComponent::UpdatePlace(Playing* playing)
{
    Actor* actor = m_actor;
    Vec3 position;
    f32 angle = playing->m_descriptor->Get()->m_angle.m_radians + actor->GetAngle();
    bbool isFlipped = actor->IsFlipped();
    if (playing->m_place == Place_Bone && playing->m_bone != -1)
    {
        AnimLightComponent* animation = actor->GetComponent<AnimLightComponent>();
        if (animation)
        {
            position = m_actor->GetPosition();
            Bone* bone = animation->GetBone(playing->m_bone);
            if (bone)
            {
                position = Vec3(bone->m_position.m_x, bone->m_position.m_y, m_actor->GetDepth());
                if (playing->m_generator->IsSet(playing->m_angleMode))
                {
                    f32 offset = playing->m_descriptor->Get()->m_angle.m_radians;
                    f32 boneAngle = GetAngle(bone->m_xAxis);
                    if (isFlipped && playing->m_generator->m_parameters.m_isFlipped)
                        angle = boneAngle + offset;
                    else
                        angle = boneAngle - offset;
                    playing->m_generator->m_startAngle = angle;
                }
                else if (playing->m_angleMode == ParticleParameters::Mode_AtStart)
                    angle = playing->m_generator->m_startAngle;
                SetInput(StringId(0x22918533), bone->m_alpha);  // "BoneAlpha"
            }
        }
    }
    else if (playing->m_place == Place_Foot)
        position = actor->GetFoot();
    else if (playing->m_place == Place_Position || playing->m_place == Place_PositionAndDepth)
        position = playing->m_position;
    else
        position = actor->GetPosition();
    if (playing->m_place != Place_PositionAndDepth)
        position.m_z = m_actor->GetDepth();
    if (playing->m_usesSpeed && m_phys)
        playing->m_generator->m_parameters.m_speed = playing->m_descriptor->Get()->m_generator.GetParameters().m_speed * SquareRoot(GetSquaredLength(m_phys->GetVelocity()));
    if (0.0f != playing->m_angle)
    {
        angle += playing->m_angle;
        playing->m_generator->m_parameters.SetAngle(Angle(angle));
    }
    else if (playing->m_usesAngle)
        playing->m_generator->m_parameters.SetAngle(Angle(angle));
    Vec3 direction = Vec3::c_xAxis;
    if (angle)
        SinCosFast(direction.m_x, direction.m_y, angle);
    if (playing->m_generator->IsSet(playing->m_generator->m_parameters.m_angleMode))
    {
        playing->m_generator->m_startAngle = angle;
        playing->m_generator->SetScale(m_actor->GetScale());
        playing->m_generator->m_parameters.SetDirection(Vec3::c_xAxis);
    }
    else if (playing->m_generator->m_parameters.m_angleMode == ParticleParameters::Mode_Never)
        playing->m_generator->m_parameters.SetDirection(direction);
    playing->m_generator->SetFlipped(isFlipped);
    Vec3 offset = playing->m_generator->m_parameters.GetOffset(direction);
    playing->m_generator->m_parameters.SetPosition(position + offset);
}

void FxBankComponent::UpdateInputs(Playing* playing, f32 time)
{
    const InputFunction& frequencyInput = playing->m_descriptor->Get()->m_frequencyInput;
    if (frequencyInput.IsUsed())
    {
        f32 frequency = frequencyInput.Get(m_inputs, Invert(playing->m_generator->m_parameters.m_period), time);
        playing->m_generator->m_parameters.m_period = frequency ? 1.0f / frequency : 0.0f;
    }
    const InputFunction& countInput = playing->m_descriptor->Get()->m_countInput;
    if (countInput.IsUsed())
        playing->m_generator->m_parameters.m_count = u32(countInput.Get(m_inputs, playing->m_generator->m_parameters.m_count, time));
    const InputFunction& unkB1C = playing->m_descriptor->Get()->m_unkB1C;
    if (unkB1C.IsUsed())
        playing->m_generator->m_unk18 = u32(unkB1C.Get(m_inputs, playing->m_generator->m_unk18, time));
    const InputFunction& speedInput = playing->m_descriptor->Get()->m_speedInput;
    if (speedInput.IsUsed())
        playing->m_generator->m_parameters.m_speed = speedInput.Get(m_inputs, playing->m_generator->m_parameters.m_speed, time);
    const InputFunction& unkB54 = playing->m_descriptor->Get()->m_unkB54;
    if (unkB54.IsUsed())
        playing->m_generator->m_parameters.m_unk88 = unkB54.Get(m_inputs, playing->m_generator->m_parameters.m_unk88, time);
    const InputFunction& unkB70 = playing->m_descriptor->Get()->m_unkB70;
    if (unkB70.IsUsed())
    {
        f32 degrees = unkB70.Get(m_inputs, ToDegrees(playing->m_generator->m_parameters.m_unkB8), time);
        playing->m_generator->m_parameters.m_unkB8 = FromDegrees(degrees);
    }
    const InputFunction& unkB8C = playing->m_descriptor->Get()->m_unkB8C;
    if (unkB8C.IsUsed())
    {
        f32 degrees = unkB8C.Get(m_inputs, ToDegrees(playing->m_generator->m_parameters.m_unkBC), time);
        playing->m_generator->m_parameters.m_unkBC = FromDegrees(degrees);
    }
    const InputFunction& alphaInput = playing->m_descriptor->Get()->m_alphaInput;
    if (alphaInput.IsUsed())
    {
        playing->m_alpha = alphaInput.Get(m_inputs, playing->m_alpha, time);
        playing->m_generator->m_alpha = playing->m_alpha;
    }
    else
        playing->m_alpha = 1.0f;
}

void FxBankComponent::UpdateBounds(Playing* playing)
{
    const ParticleGenerator* generator = playing->m_generator;
    const ParticleParameters& parameters = generator->m_parameters;
    if (generator->m_isInWorld)
        m_actor->AddToBounds(parameters.GetBounds());
    else
    {
        Aabb bounds(MultiplyEach(parameters.GetBounds().GetMin(), m_actor->GetScale()));
        bounds.Include(MultiplyEach(parameters.GetBounds().GetMax(), m_actor->GetScale()));
        bounds.Move(parameters.GetPosition2());
        m_actor->AddToBounds(bounds);
    }
}

void FxBankComponent::Playing::Reset()
{
    if (m_poolIndex >= 0)
    {
        ParticleGenerator::Release(m_generator, m_poolIndex);
        m_generator = NULL;
        m_poolIndex = -1;
    }
    else
    {
        delete m_generator;
        m_generator = NULL;
    }
    m_descriptor = NULL;
    m_state = State_None;
    m_isAtFoot = 0;
    m_usesSpeed = 1;
    m_usesAngle = 0;
    m_usesAlpha = 1;
    m_angle = 0.0f;
    m_bone = -1;
    m_angleMode = ParticleParameters::Mode_Never;
    m_position = Vec3::c_zero;
    m_delay = 0.0f;
    m_name = StringId::c_invalid;
    m_place = Place_Actor;
    m_hasOwnMaterial = 1;
    m_material = NULL;
    m_alpha = 1.0f;
}

}  // namespace engine

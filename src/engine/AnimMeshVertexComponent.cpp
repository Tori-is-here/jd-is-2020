#include "AnimMeshVertexComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "ResourceKey.h"
#include "ResourceSet.h"
#include "Serializer.h"
#include "Texture.h"

#include <algorithm>

namespace engine {

void AnimMeshVertexComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimMeshVertexComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isAnimated);
    serializer.SerializePath(NULL, m_path);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializePathPointer(NULL, m_material.GetTexturePath(0));
    serializer.EndCondition();
    SerializeMember(serializer, m_material, flags);
    serializer.SerializeS32(NULL, m_useBatches);
    serializer.SerializeS32(NULL, m_unk1B8);
    serializer.SerializeS32(NULL, m_useScale);
}

AnimMeshVertexComponent_Template::AnimMeshVertexComponent_Template() : m_useBatches(1), m_isAnimated(0), m_unk1B8(1), m_useScale(1) {}

AnimMeshVertexComponent_Template::~AnimMeshVertexComponent_Template() {}

void AnimMeshVertexComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimMeshVertexComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    GraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeVector(serializer, m_elements, flags);
    serializer.SerializeF32(NULL, m_batchDepth);
    SerializeMember(serializer, m_bounds, flags);
}

AnimMeshVertexComponent::AnimMeshVertexComponent()
    : m_lastFrame(0), m_canUseBatches(1), m_useBatches(0), m_followsActor(1), m_material(-1), m_batchDepth(10.0f), m_isVisible(1)
{
    m_bounds.SetEmpty();
}

AnimMeshVertexComponent::~AnimMeshVertexComponent() {}

void AnimMeshVertexComponent::Load(u32 mode)
{
    GraphicComponent::Load(mode);
    m_actor->AddListener(EventShow::c_id, this);
    if (m_bounds.IsValid())
        m_actor->AddToBounds(GetMeshBounds());
}

Aabb AnimMeshVertexComponent::GetMeshBounds() const
{
    Aabb bounds = m_bounds;
    bounds.Scale(m_actor->GetScale());
    if (m_actor->IsFlipped())
        bounds.Flip();
    bounds.Rotate(m_actor->GetAngle());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    return bounds;
}

inline Transform2 AnimMeshVertexComponent::GetTransform() const
{
    return Transform2(m_actor->GetPosition(), m_actor->GetAngle(), GetTemplate()->m_useScale ? m_actor->GetScale() : Vec2::c_one, m_actor->IsFlipped() != 0);
}

void AnimMeshVertexComponent::UpdateBounds(bbool local)
{
    if (!local && m_bounds.IsValid())
    {
        m_actor->AddToBounds(GetMeshBounds());
        return;
    }
    u32 count = m_instances.size();
    if (!count)
        return;
    Aabb bounds;
    Aabb box;
    const AnimMeshVertex* data = GetTemplate()->GetData();
    u32 animationCount = data->GetAnimationCount();
    bbool move = m_followsActor && !local;
    Transform2 transform = move ? GetTransform() : Transform2::GetIdentity();
    for (u32 i = 0; i < count; ++i)
    {
        const AnimMeshVertexInstance& instance = m_instances[i];
        if (instance.m_animation < animationCount)
        {
            const Transform2 full = transform.Transform(instance.m_transform);
            box = data->GetBounds(instance.m_animation);
            const Vec2& first = reinterpret_cast<const Vec2&>(full.Transform(Merge(box.GetMin(), box.GetMax())));
            Aabb point(first);
            if (i == 0)
                bounds = point;
            else
                bounds.Add(first);
            bounds.Add(reinterpret_cast<const Vec2&>(full.Transform(Merge(box.GetMax(), box.GetMin()))));
            bounds.Add(reinterpret_cast<const Vec2&>(full.Transform(box.GetMin())));
            bounds.Add(reinterpret_cast<const Vec2&>(full.Transform(box.GetMax())));
        }
    }
    if (local)
        m_bounds = bounds;
    else
        m_actor->AddToBounds(bounds);
}

void AnimMeshVertexComponent::ReceiveEvent(GameEvent* event)
{
    GraphicComponent::ReceiveEvent(event);
    if (EventShow* show = DynamicCast<EventShow>(event, EventShow::c_id))
        SetAlpha(show->GetAlpha());
}

void AnimMeshVertexComponent::Update(f32 time)
{
    GraphicComponent::Update(time);
    u32 frame = g_engine.m_frame;
    u32 elapsed = frame - m_lastFrame;
    m_lastFrame = frame;
    Aabb unused[2];
    const AnimMeshVertex* data = GetTemplate()->GetData();
    u32 animationCount = data->GetAnimationCount();
    u32 count = m_instances.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_instances[i].m_animation < animationCount)
        {
            const AnimMeshVertex::Animation& animation = data->GetAnimation(m_instances[i].m_animation);
            m_instances[i].m_frame = (elapsed + m_instances[i].m_frame) % animation.size();
        }
    }
    UpdateBounds(0);
}

void AnimMeshVertexComponent::UpdateSettings(const Vector<View*>& views)
{
    m_settings = AnimMeshVertexSettings(m_parameters, m_material, m_actor->GetDepth(), GetViewMask(views));
    m_settings.m_parameters.m_color.m_a = m_alpha * m_settings.m_parameters.m_color.m_a;
    const Box& box = m_actor->GetBounds();
    m_settings.m_bounds.Grow(Aabb(reinterpret_cast<const Vec2&>(box.GetMin()), reinterpret_cast<const Vec2&>(box.GetMax())));
}

void AnimMeshVertexComponent::Draw(void* views)
{
    if (!m_isVisible)
        return;
    const AnimMeshVertex* data = GetTemplate()->GetData();
    UpdateSettings(*static_cast<const Vector<View*>*>(views));
    if (m_batches.size() == 0)
    {
        if (m_followsActor)
        {
            Transform2 transform = GetTransform();
            GetUnk30C()->DrawInstances(data, m_instances, m_settings, transform, 0.0f, 0);
        }
        else
            GetUnk30C()->DrawInstances(data, m_instances, m_settings, Transform2::GetIdentity(), 0.0f, 0);
    }
    else
    {
        f32 depth = m_settings.m_depth;
        for (Vector<Batch>::Iterator i = m_batches.begin(); i != m_batches.end(); ++i)
        {
            m_settings.m_depth = depth + i->m_depth;
            if (m_followsActor)
            {
                Transform2 transform = GetTransform();
                GetUnk30C()->DrawInstances(data, m_instances.begin() + i->m_first, m_instances.begin() + (i->m_first + i->m_count), m_settings, transform, 0.0f, 0);
            }
            else
                GetUnk30C()->DrawInstances(data, m_instances.begin() + i->m_first, m_instances.begin() + (i->m_first + i->m_count), m_settings, Transform2::GetIdentity(), 0.0f, 0);
        }
    }
}

void AnimMeshVertexComponent::Unk8C()
{
    m_material = GetUnk30C()->AddMaterial(GetTemplate()->m_material);
    m_lastFrame = g_engine.m_frame;
    CreateInstances(0);
    Vector<View*> views;
    UpdateSettings(views);
    UpdateBounds(1);
}

static bbool IsBelow(const AnimMeshVertexInstance& a, const AnimMeshVertexInstance& b) { return a.m_transform.m_depth < b.m_transform.m_depth; }

void AnimMeshVertexComponent::CreateInstances(bbool replace)
{
    const AnimMeshVertex* data = GetTemplate()->GetData();
    s32 count = m_elements.size();
    if (!count || !data)
        return;
    if (!replace && m_instances.size())
        return;
    m_instances.resize(count);
    Vector<AnimMeshVertexInstance>::Iterator instance = m_instances.begin();
    for (Vector<AnimMeshVertexElement>::Iterator i = m_elements.begin(); i != m_elements.end(); ++i, ++instance)
    {
        instance->SetAnimation(data, i->m_animation);
        instance->m_color = i->m_color;
        instance->m_transform.Set(i->m_position, i->m_angle, i->m_scale, i->m_flip);
    }
    std::sort(m_instances.begin(), m_instances.end(), IsBelow);
    CreateBatches(0);
    if (replace)
    {
        UpdateBounds(1);
        UpdateBounds(0);
    }
}

void AnimMeshVertexComponent::CreateBatches(bbool single)
{
    if (single)
        m_canUseBatches = 0;
    m_batches.clear();
    bbool useBatches = m_canUseBatches && GetTemplate()->m_useBatches;
    if (!useBatches && !m_useBatches)
        return;
    Batch* batch = NULL;
    for (Vector<AnimMeshVertexInstance>::Iterator i = m_instances.begin(); i != m_instances.end(); ++i)
    {
        if (!batch || i->m_transform.m_depth - batch->m_depth > m_batchDepth)
        {
            batch = &m_batches.push_back();
            batch->m_first = i - m_instances.begin();
            batch->m_count = 1;
            batch->m_depth = i->m_transform.m_depth;
        }
        else
            ++batch->m_count;
    }
    if (m_batches.size() == 1)
        m_batches[0].m_depth = 0.0f;
}

bbool AnimMeshVertexComponent_Template::Load(bbool unk)
{
    bbool result = GraphicComponent_Template::Load(unk);
    ResourceSet* resources = m_actorTemplate->GetResourceSet();
    TextureReference resource = resources->Load(ResourceType_AnimMeshVertex, ResourceKey(m_path));
    m_resource = resource;
    m_material.Load(resources);
    return result;
}

void AnimMeshVertexComponent_Template::Unload(bbool unk)
{
    m_material.Unload(m_actorTemplate->GetResourceSet());
    GraphicComponent_Template::Unload(unk);
}

const AnimMeshVertex* AnimMeshVertexComponent_Template::GetData() const
{
    if (!m_resource.IsValid())
        return NULL;
    return static_cast<const AnimMeshVertex*>(m_resource.Get()->GetData());
}

}  // namespace engine

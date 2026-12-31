#include "ActorBinding.h"

#include "Actor.h"
#include "AnimLightComponent.h"
#include "Engine.h"
#include "Serializer.h"
#include "Transform2.h"
#include "WorldManager.h"

namespace engine {

// A named place of an actor
struct Point {
    StringId m_name;
    Transform2 m_transform;  // relative to the scene
};

// The point with that name, or NULL
const Point* FindPoint(Actor* actor, const StringId& name);

// Members with less than 32 bits are serialised as whole numbers
#define SERIALIZE_FLAG(serializer, name, member)                                                                                 \
    {                                                                                                                            \
        u32 value = member;                                                                                                      \
        serializer.Unk50(name, value, 0);                                                                                        \
        member |= 0xFFFFFFFF;                                                                                                    \
        member = value;                                                                                                          \
    }

void ActorBinding::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ActorBinding::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, 0xF0))
    {
        serializer.SerializeObjectPath(NULL, m_path);
        serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Type_Actor, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Type_Bone, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(Type_Point, NULL);
        serializer.EndEnum();
        serializer.SerializeU32(NULL, m_typeValue);
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0xF3))
    {
        if (serializer.BeginCondition(flags, 0x2))
        {
            Actor* parent = DynamicCast<Actor>(static_cast<BaseObject*>(m_parent.Get()), Actor::c_id);
            String8 name(parent ? parent->GetName() : "");
            serializer.UnkE0(1);
            serializer.SerializeString(NULL, name);
            serializer.UnkE0(0);
        }
        serializer.EndCondition();
        serializer.SerializeVec3(NULL, m_initialPosition);
        serializer.Unk80(NULL, reinterpret_cast<u32&>(m_initialAngle));
        serializer.SerializeVec2(NULL, m_scale);
        SERIALIZE_FLAG(serializer, "useParentFlip", m_useParentFlip);
        {
            u32 value = m_scaleMode;
            serializer.UnkB0("scaleInheritProp", value, 2);
            m_scaleMode |= 0xFFFFFFFF;
            m_scaleMode = value;
        }
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(ScaleMode_Unk0, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(ScaleMode_Unk1, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(ScaleMode_Unk2, NULL);
        serializer.EndEnum();
        SERIALIZE_FLAG(serializer, "useParentAlpha", m_useParentAlpha);
        SERIALIZE_FLAG(serializer, "useParentColor", m_useParentColor);
        SERIALIZE_FLAG(serializer, "removeWithParent", m_removeWithParent);
    }
    serializer.EndCondition();
    if (flags & 0x50 && !(serializer.m_flags & Serializer::Flag_Unk4))
    {
        m_position = m_initialPosition;
        m_angle = m_initialAngle;
        m_changed = 1;
    }
}

ActorBinding::ActorBinding()
    : m_scaleMode(ScaleMode_Unk2), m_useParentFlip(0), m_useParentAlpha(0), m_useParentColor(0), m_removeWithParent(0),
      m_type(Type_Actor), m_typeValue(0), m_isRuntime(0), m_initialPosition(Vec3::c_zero), m_position(Vec3::c_zero),
      m_initialScale(Vec2::c_one), m_scale(Vec2::c_one), m_initialAngle(0.0f), m_angle(0.0f), m_unk64(0), m_changed(1)
{
}

void ActorBinding::OnActivate(Actor* actor)
{
    Cell* cell = actor->GetCell();
    Actor* parent = static_cast<Actor*>(m_parent.Get());
    if (parent && parent->GetCell() && cell->GetParent() != parent->GetCell())
        GetWorldManager()->GetCells().Attach(parent->GetCell(), cell);
}

void ActorBinding::OnDeactivate(Actor* actor)
{
    Cell* cell = actor->GetCell();
    if (cell->GetParent())
    {
        if (m_parent.Get())
            GetWorldManager()->GetCells().Detach(cell->GetParent(), cell);
    }
}

ActorChildren::ActorChildren() : m_owner(NULL) {}

void ActorChildren::Add(Actor* child, bbool unk)
{
    if (m_owner)
    {
        m_children.push_back(ObjectReference(child->GetHandle()));
        ActorBinding* binding = child->GetBinding();
        binding->SetParent(m_owner->GetHandle());
        if (m_owner->IsActive() && child->IsActive())
            GetWorldManager()->GetCells().Attach(m_owner->GetCell(), child->GetCell());
        UpdateChild(child, binding, unk);
        PlaceChild(child);
        if (binding->GetType() == ActorBinding::Type_Bone && binding->GetTypeValue() != 0xFFFFFFFF)
        {
            AnimLightComponent* component = m_owner->GetComponent<AnimLightComponent>();
            if (component)
                component->SetHasBoundActors();
        }
    }
}

inline u32 ActorChildren::FindIndex(Handle handle) const
{
    for (u32 i = 0; i < m_children.size(); ++i)
    {
        if (m_children[i].GetHandle() == handle)
            return i;
    }
    return 0xFFFFFFFF;
}

// The last one takes its place
inline void ActorChildren::RemoveAt(u32 i)
{
    m_children[i] = m_children[m_children.size() - 1];
    m_children.pop_back();
}

void ActorChildren::Remove(Actor* child)
{
    RemoveAt(FindIndex(child->GetHandle()));
    child->GetBinding()->SetParent(ObjectReference());
    if (m_owner->IsActive() && child->IsActive())
        GetWorldManager()->GetCells().Detach(m_owner->GetCell(), child->GetCell());
}

Actor* ActorChildren::Find(const char* name)
{
    for (u32 i = 0; i < m_children.size(); ++i)
    {
        Actor* child = static_cast<Actor*>(static_cast<BaseObject*>(m_children[i].Get()));
        if (child && child->GetName().Equals(name, 0))
            return child;
    }
    return NULL;
}

void ActorChildren::Activate()
{
    Cell* cell = m_owner->GetCell();
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
    {
        Actor* child = Get(i);
        if (child == m_owner)
        {
            // It can't follow itself
            Actor* actor = DynamicCast<Actor>(child, Actor::c_id);
            if (actor)
                Remove(actor);
            else
                RemoveAt(i);
            m_owner->SetBinding(NULL, 0);
            --count;
        }
        else if (child->GetCell() && child->GetCell()->GetParent() != cell)
            GetWorldManager()->GetCells().Attach(cell, child->GetCell());
    }
}

void ActorChildren::Deactivate()
{
    Cell* cell = m_owner->GetCell();
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
    {
        Actor* child = Get(i);
        if (child->GetCell() && child->GetCell()->GetParent() == cell)
            GetWorldManager()->GetCells().Detach(cell, child->GetCell());
    }
}

void ActorChildren::Update(f32 time)
{
    bbool ownerMoved = HasOwnerMoved();
    u32 count = m_children.size();
    if (count)
    {
        Box bounds = Box();
        bbool updated = 0;
        Vector<ObjectReference>::Iterator end = m_children.end();
        for (Vector<ObjectReference>::Iterator i = m_children.begin(); i != end; ++i)
        {
            Actor* child = static_cast<Actor*>(static_cast<BaseObject*>(i->Get()));
            ActorBinding* binding = child->GetBinding();
            if (!binding->GetUnk64() && (ownerMoved || binding->HasChanged()))
            {
                if (!updated)
                    bounds = m_owner->GetBounds();
                updated = 1;
                UpdateChild(child, binding, 0);
                binding->ClearChanged();
                bounds.Add(child->GetBounds());
            }
        }
        if (updated)
            m_owner->SetBounds(bounds);
    }
}

f32 ActorBinding::GetParentAlpha() const
{
    f32 alpha = 1.0f;
    void* object = m_parent.Get();
    Actor* parent = static_cast<Actor*>(object);
    if (parent)
    {
        AnimLightComponent* anim = parent->GetComponent<AnimLightComponent>();
        switch (m_type)
        {
            case Type_Actor:
            case Type_Point:
                if (anim)
                    alpha = anim->GetAlpha();
                else
                {
                    GraphicComponent* graphic = parent->GetComponent<GraphicComponent>();
                    if (graphic)
                        alpha = graphic->GetAlpha();
                }
                break;
            case Type_Bone:
                if (anim && anim->IsReady() && anim->IsPlaying())
                {
                    u32 i = anim->FindBone(m_typeValue);
                    if (i != 0xFFFFFFFF)
                    {
                        Bone* bone = anim->GetBone(i);
                        if (bone)
                            alpha = bone->m_alpha;
                    }
                }
                break;
        }
    }
    return alpha;
}

inline const Color& ActorBinding::GetParentColor() const
{
    static const Color s_default(1.0f, 1.0f, 1.0f, 1.0f);
    Actor* parent = static_cast<Actor*>(HandleTable::Get(m_parent.GetHandle()));
    if (parent)
    {
        AnimLightComponent* anim = parent->GetComponent<AnimLightComponent>();
        if (m_type == Type_Actor || m_type == Type_Point)
        {
            if (anim)
                return anim->GetColor();
            GraphicComponent* graphic = parent->GetComponent<GraphicComponent>();
            if (graphic)
                return graphic->GetColor();
        }
    }
    return s_default;
}

void ActorChildren::UpdateChild(Actor* child, ActorBinding* binding, bbool recursive)
{
    Vec3 position;
    f32 angle;
    if (GetScenePlace(binding, binding->GetPosition(), binding->GetAngle(), position, angle))
    {
        if (binding->UsesParentFlip())
            child->SetFlip(m_owner->IsFlipped());
        switch (binding->GetScaleMode())
        {
            case ActorBinding::ScaleMode_Unk0:
                child->SetScale(m_owner->GetScale());
                break;
            case ActorBinding::ScaleMode_Unk2:
                child->SetScale(m_owner->GetScale() * child->GetBinding()->GetScale());
                break;
        }
        if (binding->UsesParentColor() || binding->UsesParentAlpha())
        {
            EventShow event;
            if (binding->UsesParentColor())
                event.SetColor(binding->GetParentColor());
            if (binding->UsesParentAlpha())
                event.SetAlpha(binding->GetParentAlpha());
            child->Send(&event);
        }
        child->TurnTo(angle);
        child->Pickable::MoveTo(position);
    }
    if (recursive)
    {
        ActorChildren& children = child->GetChildren();
        u32 count = children.m_children.size();
        for (u32 i = 0; i < count; ++i)
        {
            Actor* next = children.Get(i);
            children.UpdateChild(next, next->GetBinding(), recursive);
        }
    }
}

void ActorChildren::Unk1520F4()
{
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
        Get(i)->Unk14D61C();
}

void ActorChildren::UnbindAll()
{
    SmallVector<Actor*, 1, 5> children;
    for (u32 i = 0; i < m_children.size(); ++i)
    {
        Actor* child = Get(i);
        if (child)
            children.Add(child);
    }
    for (u32 i = 0; i < children.GetSize(); ++i)
        Remove(children[i]);
    m_children.clear();
}

void ActorChildren::OnParentRemoved()
{
    while (m_children.size())
    {
        for (u32 i = 0; i < m_children.size(); ++i)
        {
            Actor* child = Get(i);
            if (child)
            {
                ActorBinding* binding = child->GetBinding();
                if (binding && !binding->GetUnk64() && binding->IsRemovedWithParent())
                    child->Remove();
            }
        }
    }
}

bbool ActorChildren::GetBasePlace(const ActorBinding* binding, Vec3& position, f32& angle) const
{
    position = Vec3::c_zero;
    angle = 0.0f;
    switch (binding->GetType())
    {
        case ActorBinding::Type_Actor:
            position = m_owner->GetPosition();
            angle = m_owner->GetAngle();
            return 1;
        case ActorBinding::Type_Bone:
        {
            AnimLightComponent* component = m_owner->GetComponent<AnimLightComponent>();
            if (component && component->IsReady() && component->IsPlaying())
            {
                u32 i = component->FindBone(binding->GetTypeValue());
                if (i != 0xFFFFFFFF)
                {
                    Bone* bone = component->GetBone(i);
                    if (bone)
                    {
                        angle = GetAngle(bone->m_xAxis);
                        position += m_owner->GetPosition();
                        angle += m_owner->GetAngle();
                        return 1;
                    }
                }
            }
            break;
        }
        case ActorBinding::Type_Point:
        {
            const Point* point = FindPoint(m_owner, binding->GetTypeValue());
            if (point)
            {
                position = point->m_transform.GetPosition();
                angle = point->m_transform.GetAngle();
                return 1;
            }
            break;
        }
    }
    return 0;
}

static inline void Transform(const Vec3& origin, f32 angle, const Vec2& scale, bbool flip, const Vec3& position, Vec3& result)
{
    result = position;
    if (flip)
        result.m_x = -result.m_x;
    result.m_x *= scale.m_x;
    result.m_y *= scale.m_y;
    f32 cos, sin;
    SinCos(cos, sin, angle);
    f32 x = result.m_x, y = result.m_y;
    result.m_x = cos * x - sin * y;
    result.m_y = sin * x + cos * y;
    result += origin;
}

bbool ActorChildren::GetScenePlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle)
{
    switch (binding->GetType())
    {
        case ActorBinding::Type_Actor:
        {
            bbool flip = binding->UsesParentFlip() && m_owner->IsFlipped();
            toAngle = m_owner->GetAngle() + angle;
            Vec3 origin = m_owner->GetPosition();
            Transform(origin, m_owner->GetAngle(), m_owner->GetScale(), flip, position, toPosition);
            return 1;
        }
        case ActorBinding::Type_Bone:
        {
            AnimLightComponent* component = m_owner->GetComponent<AnimLightComponent>();
            if (component && component->IsReady() && component->IsPlaying())
            {
                u32 i = component->FindBone(binding->GetTypeValue());
                if (i != 0xFFFFFFFF)
                {
                    Bone* bone = component->GetBone(i);
                    if (bone)
                    {
                        bbool flip = binding->UsesParentFlip() && m_owner->IsFlipped();
                        f32 depth = m_owner->GetPosition().m_z;
                        Vec3 local(position);
                        if (flip)
                        {
                            local = Vec3(-local.m_x, -local.m_y, local.m_z);
                            angle = 3.1415927f - angle;
                        }
                        toAngle = m_owner->GetAngle() + GetAngle(bone->m_xAxis) + angle;
                        Vec3 origin = m_owner->GetPosition() + Vec3(bone->m_position.m_x, bone->m_position.m_y, depth);
                        Transform(origin, GetAngle(bone->m_xAxis), m_owner->GetScale(), flip, local, toPosition);
                        return 1;
                    }
                }
            }
            return 0;
        }
        case ActorBinding::Type_Point:
        {
            const Point* point = FindPoint(m_owner, binding->GetTypeValue());
            if (point)
            {
                toAngle = point->m_transform.TransformAngle(angle);
                toPosition = point->m_transform.Transform(position);
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

bbool ActorChildren::GetLocalPlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle)
{
    if (binding->GetType() == ActorBinding::Type_Point)
    {
        Actor* owner = m_owner;
        const Point* point = FindPoint(owner, binding->GetTypeValue());
        if (point)
        {
            toPosition = point->m_transform.InverseTransform(position);
            toAngle = point->m_transform.InverseTransformAngle(angle);
            return 1;
        }
        return 0;
    }
    Vec3 origin;
    f32 originAngle;
    if (GetBasePlace(binding, origin, originAngle))
    {
        toAngle = angle - originAngle;
        toPosition = position - origin;
        f32 sin, cos;
        SinCos(cos, sin, -originAngle);
        f32 x = toPosition.m_x;
        toPosition.m_x = cos * x - sin * toPosition.m_y;
        toPosition.m_y = x * sin + cos * toPosition.m_y;
        toPosition.m_x /= m_owner->GetScale().m_x;
        toPosition.m_y /= m_owner->GetScale().m_y;
        if (binding->UsesParentFlip() && m_owner->IsFlipped())
            toPosition.m_x = -toPosition.m_x;
        return 1;
    }
    return 0;
}

// The same as what GetBasePlace gives, but for the initial places. The scale is
// not part of the transform
static bbool GetInitialBase(Actor* owner, const ActorBinding* binding, Transform2& transform, Vec2& scale)
{
    scale = Vec2::c_one;
    switch (binding->GetType())
    {
        case ActorBinding::Type_Actor:
        {
            scale = owner->GetInitialSceneScale();
            bbool flip = binding->UsesParentFlip() && owner->GetInitialSceneFlip();
            f32 angle = owner->GetInitialSceneAngle(0);
            transform.Set(owner->GetInitialScenePosition(0), angle, Vec2::c_one);
            if (flip)
                transform.m_xAxis = transform.m_xAxis * -1.0f;
            return 1;
        }
        case ActorBinding::Type_Bone:
        {
            scale = owner->GetScale();
            AnimLightComponent* component = owner->GetComponent<AnimLightComponent>();
            if (component && component->IsReady() && component->IsPlaying())
            {
                u32 i = component->FindBone(binding->GetTypeValue());
                if (i != 0xFFFFFFFF)
                {
                    Bone* bone = component->GetBone(i);
                    if (bone)
                    {
                        bbool flip = owner->IsFlipped();
                        f32 angle = owner->GetAngle() + GetAngle(bone->m_xAxis);
                        Vec3 local(bone->m_position.m_x, bone->m_position.m_y, owner->GetPosition().m_z);
                        transform.Set(owner->GetPosition() + local, angle, Vec2::c_one);
                        if (flip)
                            transform.m_xAxis = transform.m_xAxis * -1.0f;
                        return 1;
                    }
                }
            }
            break;
        }
        case ActorBinding::Type_Point:
        {
            const Point* point = FindPoint(owner, binding->GetTypeValue());
            if (point)
            {
                transform = point->m_transform;
                return 1;
            }
            break;
        }
    }
    return 0;
}

bbool ActorChildren::GetInitialScenePlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition,
                                          f32& toAngle)
{
    Transform2 transform;
    Vec2 scale;
    if (GetInitialBase(m_owner, binding, transform, scale))
    {
        toAngle = transform.TransformAngle(angle);
        if (IsNearlyEqual(scale, Vec2::c_zero))
            toPosition = transform.GetPosition();
        else
        {
            transform.SetScale(scale);
            toPosition = transform.Transform(position);
        }
        return 1;
    }
    return 0;
}

bbool ActorChildren::GetInitialLocalPlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition,
                                          f32& toAngle)
{
    Transform2 transform;
    Vec2 scale;
    if (GetInitialBase(m_owner, binding, transform, scale))
    {
        toAngle = transform.InverseTransformAngle(angle);
        if (!IsNearlyEqual(scale, Vec2::c_zero))
            transform.Set(transform.GetPosition(), transform.GetAngle(), scale);
        toPosition = transform.InverseTransform(position);
        return 1;
    }
    return 0;
}

void ActorChildren::PlaceChild(Actor* child)
{
    Transform2 transform;
    Vec2 scale;
    ActorBinding* binding = child->GetBinding();
    if (GetInitialBase(m_owner, binding, transform, scale))
    {
        switch (binding->GetScaleMode())
        {
            case ActorBinding::ScaleMode_Unk0:
            case ActorBinding::ScaleMode_Unk2:
                child->SetInitialSceneScale(m_owner->GetInitialSceneScale(), 0, NULL);
                break;
        }
        if (binding->UsesParentFlip())
            child->SetInitialSceneFlip(m_owner->GetInitialSceneFlip(), 0, NULL);
        child->SetAngle(transform.TransformAngle(binding->GetInitialAngle()), 0, 0);
        if (!IsNearlyEqual(scale, Vec2::c_zero))
            transform.Set(transform.GetPosition(), transform.GetAngle(), scale);
        child->SetPosition(transform.Transform(binding->GetInitialPosition()), 0);
    }
}

bbool ActorChildren::HasOwnerMoved()
{
    Actor* owner = m_owner;
    if (owner->HaveBoundsChanged())
        return 1;
    GraphicComponent* component = owner->GetComponent<GraphicComponent>();
    if (component && component->HasAlphaChanged())
    {
        component->ClearAlphaChanged();
        return 1;
    }
    return 0;
}

}  // namespace engine

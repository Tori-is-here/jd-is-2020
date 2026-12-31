#include "Actor.h"
#include "CameraController.h"
#include "CameraModifierComponent.h"
#include "Engine.h"
#include "LinkComponent.h"
#include "ResourceManager.h"
#include "Scene.h"
#include "World.h"

#include <float.h>
#include <math.h>

namespace engine {

// Shows the camera an object, or lets it forget one
class EventRegisterCameraSubject : public GameEvent {
public:
    static const u32 c_id = 0x645157D0;

    enum Action { Action_None, Action_Add, Action_Remove };

    virtual void Unk1C();
    virtual ObjectReference GetObject() const;

    const ObjectReference& GetSenderReference() const { return reinterpret_cast<const ObjectReference&>(m_unk4); }
    s32 GetAction() const { return m_action; }
    s32 GetChildAction() const { return m_childAction; }
    f32 GetTime() const { return m_time; }

private:
    s32 m_action;
    s32 m_childAction;  // for the actors that the sender is linked to
    u32 m_unk18;
    f32 m_time;
};

FixedVector<CameraControllerManager*, 1> CameraControllerManager::s_managers;

CameraControllerManager::CameraControllerManager()
    : m_aspectRatio(1.0f), m_unk8(0), m_subjectsReset(0), m_wasReset(0), m_unk64(13.0f), m_camera(Camera_Main), m_blend(0.0f),
      m_nextOrder(1), m_entries(10), m_modifiers(50), m_activeModifiers(50), m_subjects(10), m_activeSubjects(10),
      m_modifiersChanged(0), m_subjectsChanged(0), m_subjectsUpdated(0), m_stopped(0), m_lastDistance(0.0f),
      m_checksDistance(0), m_ignoresShake(0), m_unk1EC(0), m_shakeTime(0.0f), m_shakeConfig(NULL)
{
    g_engine.m_events->AddListener(EventRegisterCameraSubject::c_id, this);
    g_engine.m_events->AddListener(EventCameraShake::c_id, this);
    g_engine.m_events->AddListener(EventCameraIgnoreShake::c_id, this);
    g_engine.m_events->AddListener(0x01F5608C, this);
    m_saved.m_subjects.Reserve(10);
}

CameraControllerManager::~CameraControllerManager()
{
    if (g_engine.m_resources && m_shakeConfig)
        g_engine.m_resources->ReleaseTemplate(m_shakeConfig->GetPath(), ObjectReference());
    g_engine.m_events->RemoveListener(EventRegisterCameraSubject::c_id, this);
    g_engine.m_events->RemoveListener(EventCameraShake::c_id, this);
    g_engine.m_events->RemoveListener(EventCameraIgnoreShake::c_id, this);
    g_engine.m_events->RemoveListener(0x01F5608C, this);
}

void CameraControllerManager::Start()
{
    Path& path = GetUnkD870()->m_unkE0->m_cameraShake;
    if (!path.IsDefault())
        m_shakeConfig = g_engine.m_resources->GetTemplate<CameraShakeConfig_Template>(path, ObjectReference());
    m_attached.Clear();
    m_movement.Set(0.0f, 0.0f, 0.0f);
    m_lastPosition.Set(0.0f, 0.0f, 0.0f);
    m_view.m_position = GetCamera()->GetPosition();
}

engine::Camera* CameraControllerManager::GetCamera() { return View::s_views[0][0]->GetCamera(); }

void CameraControllerManager::Reset()
{
    m_wasReset = 1;
    m_subjectsReset = 1;
    u32 count = m_entries.GetSize();
    for (u32 i = 0; i < count; ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.m_controller)
        {
            entry.m_controller->Teleport(m_view.m_position);
            entry.m_unk8 = entry.m_target;
            entry.m_weight = entry.m_target;
            entry.m_velocity = Vec3::c_zero;
            entry.m_view.m_position = m_view.m_position;
        }
        else
            entry.m_weight = 0.0f;
    }
    for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
        m_modifiers[i]->ResetArea();
    m_blend = 1.0f;
    RestoreSaved(1.0f);
    StopShake();
    SetChecksDistance(0);
}

void CameraControllerManager::SetChecksDistance(bbool x)
{
    m_lastDistance = 0.0f;
    m_checksDistance = x && m_blend < 1.0f;
}

void CameraControllerManager::UpdateView(f32 time)
{
    CameraView current;
    CameraView view;
    Vec3 old = m_view.m_position;
    f32 frequency = 0.0f;
    if (time > 0.0f)
        frequency = 1.0f / time;

    if (m_entries.GetSize())
    {
        UpdateSavedWeight();
        f32 total = m_saved.m_weight;
        m_view.m_position = total * m_saved.m_view.m_position;
        m_view.m_fieldOfView = m_saved.m_view.m_fieldOfView * total;
        m_view.m_distance = m_saved.m_view.m_distance * total;
        m_view.m_direction = total * m_saved.m_view.m_direction;
        m_view.m_up = total * m_saved.m_view.m_up;
        m_view.m_unk2C = m_saved.m_view.m_unk2C * total;
        m_view.m_unk30 = 0;

        for (u32 i = 0; i < m_entries.GetSize(); ++i)
        {
            Entry& entry = m_entries[i];
            entry.UpdateWeight(m_blend);
            total += entry.m_weight;
            if (entry.m_controller)
            {
                entry.m_controller->GetView(view);
                if (entry.m_view.m_position.Differs(Vec3::c_infinity))
                    entry.m_velocity = frequency * (view.m_position - entry.m_view.m_position);
                else
                    entry.m_velocity = Vec3::c_zero;
                entry.m_view = view;
                if (entry.IsCurrent())
                    current = view;
            }
            else
            {
                entry.m_view.m_position += time * entry.m_velocity;
                view = entry.m_view;
            }
            m_view.m_position += entry.m_weight * view.m_position;
            m_view.m_direction += entry.m_weight * view.m_direction;
            m_view.m_up += entry.m_weight * view.m_up;
            m_view.m_fieldOfView += view.m_fieldOfView * entry.m_weight;
            m_view.m_distance += view.m_distance * entry.m_weight;
            m_view.m_unk2C += view.m_unk2C * entry.m_weight;
            m_view.m_unk30 |= view.m_unk30;
        }

        if (total > 0.0f)
        {
            f32 scale = 1.0f / total;
            m_view.m_position *= scale;
            m_view.m_fieldOfView *= scale;
            m_view.m_distance *= scale;
            m_view.m_unk2C *= scale;
            m_view.m_direction *= scale;
            m_view.m_up *= scale;
        }
        else
            m_view = CameraView();
    }

    if (m_checksDistance)
    {
        f32 distance = (current.m_position - m_view.m_position).GetSquaredLength();
        if (m_lastDistance > 0.0f && distance > 0.00001f + m_lastDistance)
            m_blend = Min(1.0f, 0.015f + m_blend);
        m_lastDistance = distance;
    }
    m_velocity = frequency * (m_view.m_position - old);
}

void CameraControllerManager::Update(f32 time)
{
    m_aspectRatio = GetCamera()->m_aspectRatio;
    UpdateSubjects();
    UpdateModifiers();
    if (m_wasReset
        || !(GetUnkD870()->m_unkC || m_stopped || (g_engine.m_game->IsPaused() && !g_engine.m_game->m_unk14)))
    {
        for (s32 i = 0; i < s32(m_entries.GetSize()); ++i)
        {
            Entry& entry = m_entries[i];
            if (entry.m_controller)
            {
                if (IsActive(entry.m_controller))
                    entry.m_controller->Update(time);
            }
            else if (!entry.IsUsed())
            {
                m_entries.RemoveAt(i);
                --i;
            }
        }
        UpdateView(time);
        UpdateShake(time);
        ApplyView();
        MoveAttached();
        ClearFlags();
    }
    ClearSubjectStates();
    UpdateVisibleArea();
}

void CameraControllerManager::ClearFlags()
{
    m_subjectsReset = 0;
    m_wasReset = 0;
    m_subjectsUpdated = 0;
}

void CameraControllerManager::ClearSubjectStates()
{
    for (u32 i = 0; i < m_subjects.GetSize(); ++i)
    {
        CameraSubject& subject = m_subjects[i];
        subject.m_unk14.m_unk0 = 0;
        subject.m_unk14.m_unk4 = 0;
        subject.m_unk1C = 0;
        subject.m_unk4 = 0;
    }
}

void CameraControllerManager::UpdateShake(f32 time)
{
    if (m_shakeTime > 0.0f)
    {
        f32 position = m_shake.m_duration - m_shakeTime;
        m_view.m_position.m_x += m_shake.m_x.GetValue(position);
        m_view.m_position.m_y += m_shake.m_y.GetValue(position);
        m_view.m_position.m_z += m_shake.m_z.GetValue(position);
        m_shakeTime -= time;
        if (m_shakeTime < 0.0f)
        {
            StopShake();
        }
    }
}

void CameraControllerManager::MoveAttached()
{
    if (IsNearlyEqual(m_lastPosition, Vec3::c_zero, 0.0f))
        m_lastPosition = m_view.m_position;
    m_movement = m_view.m_position - m_lastPosition;
    for (u32 i = 0; i < m_attached.GetSize(); ++i)
    {
        Attached& attached = m_attached[i];
        BaseObject* object = static_cast<BaseObject*>(attached.m_object.Get());
        if (object)
        {
            Pickable* pickable = DynamicCast<Pickable>(object, Pickable::c_id);
            if (pickable)
            {
                Vec3 position = pickable->GetPosition();
                position += m_movement;
                if (attached.m_movesInitialPosition)
                    pickable->SetPosition(pickable->GetInitialScenePosition() + m_movement, 1, 0, 0);
                pickable->MoveTo(position);
            }
        }
        else
        {
            m_attached.RemoveAt(i);
            --i;
        }
    }
    m_lastPosition = m_view.m_position;
}

void CameraControllerManager::ApplyView()
{
    engine::Camera* camera = GetCamera();
    camera->SetPosition(m_view.m_position);
    camera->SetDirection(m_view.m_direction);
    camera->SetUp(m_view.m_up);
    camera->SetUnkE0(m_view.m_unk2C);
    camera->m_fieldOfView = m_view.m_fieldOfView;
    camera->m_mirror = m_view.m_unk30;
    camera->Apply();
}

void CameraControllerManager::ReceiveEvent(GameEvent* event)
{
    if (EventRegisterCameraSubject* x = DynamicCast<EventRegisterCameraSubject>(event, EventRegisterCameraSubject::c_id))
        OnRegisterSubject(x);
    else if (EventCameraShake* x = DynamicCast<EventCameraShake>(event, EventCameraShake::c_id))
        StartShake(x->GetName());
    else if (EventCameraIgnoreShake* x = DynamicCast<EventCameraIgnoreShake>(event, EventCameraIgnoreShake::c_id))
        m_ignoresShake = x->IsIgnored();
}

CameraControllerManager* CameraControllerManager::Get(u32 camera)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (camera == manager->m_camera)
            return manager;
    }
    return NULL;
}

void CameraControllerManager::RemoveSubject(u32 cameras, const ObjectReference& object)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->RemoveSubject(object);
    }
}

void CameraControllerManager::DeleteAll()
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        delete s_managers[i];
        s_managers[i] = NULL;
    }
    s_managers.clear();
}

void CameraControllerManager::Start(u32 cameras)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->Start();
    }
}

inline void CameraControllerManager::Restart(const Vec3& position)
{
    m_unk1EC = 0;
    UpdateSubjects();
    UpdateModifiers();
    m_view = CameraView();
    m_view.m_position = position;
    Reset();
    ApplyModifiers(m_view);
    ApplyView();
}

void CameraControllerManager::Restart(u32 cameras, const Vec3& position)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->Restart(position);
    }
}

void CameraControllerManager::Teleport(u32 cameras, const Vec3& position)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
        {
            manager->m_view.m_position = position;
            manager->ApplyView();
        }
    }
}

void CameraControllerManager::SetStopped(u32 cameras, bbool x)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->m_stopped = x;
    }
}

void CameraControllerManager::ClearSubjects(u32 cameras)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->ClearSubjects();
    }
}

void CameraControllerManager::Update(u32 cameras, f32 time)
{
    for (u32 i = 0; i < s_managers.size(); ++i)
    {
        CameraControllerManager* manager = s_managers[i];
        if (cameras & manager->m_camera)
            manager->Update(time);
    }
}

void CameraControllerManager::StartShake(const StringId& name)
{
    if (m_ignoresShake || m_unk1EC)
        return;
    if (name.IsValid() && m_shakeConfig)
    {
        const Vector<CameraShake>& shakes = m_shakeConfig->GetShakes();
        const CameraShake* i = shakes.begin();
        const CameraShake* end = shakes.end();
        for (; i != end; ++i)
        {
            if (i->GetName() == name)
                break;
        }
        if (i != end && i->IsValid())
        {
            m_shake = *i;
            m_shakeTime = m_shake.m_duration;
        }
    }
}

void CameraControllerManager::Add(CameraController* controller)
{
    for (u32 i = 0; i < m_entries.GetSize(); ++i)
    {
        if (m_entries[i].m_controller == controller)
            return;
    }
    m_entries.Add(Entry(controller));
}

void CameraControllerManager::Remove(CameraController* controller)
{
    for (u32 i = 0; i < m_entries.GetSize(); ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.m_controller == controller)
        {
            if (!entry.m_view.m_position.Differs(Vec3::c_infinity))
                m_entries.RemoveAt(i);
            else
            {
                entry.m_controller = NULL;
                entry.m_target = 0.0f;
            }
            return;
        }
    }
}

bbool CameraControllerManager::IsCurrent(CameraController* controller) { return controller == GetCurrent(); }

void CameraControllerManager::Activate(CameraController* controller, f32 time)
{
    m_lastDistance = 0.0f;
    m_checksDistance = 0;
    m_saved.m_target = 0.0f;
    Entry* found = NULL;
    u32 count = m_entries.GetSize();
    for (u32 i = 0; i < count; ++i)
    {
        Entry& entry = m_entries[i];
        entry.m_target = 0.0f;
        if (entry.m_controller == controller)
            found = &entry;
    }
    if (found)
    {
        found->m_target = 1.0f;
        found->m_order = m_nextOrder;
        m_blend = time;
        ++m_nextOrder;
    }
    else
        ActivateNext(m_blend, NULL);
}

void CameraControllerManager::ActivateNext(f32 time, const Entry* except)
{
    Entry* found = NULL;
    u32 order = 0;
    u32 count = m_entries.GetSize();
    for (u32 i = 0; i < count; ++i)
    {
        Entry& entry = m_entries[i];
        entry.m_target = 0.0f;
        if (&entry != except && entry.m_controller && entry.m_order > order && IsActive(entry.m_controller))
        {
            found = &entry;
            order = entry.m_order;
        }
    }
    if (found)
    {
        found->m_target = 1.0f;
        m_blend = time;
    }
    m_lastDistance = 0.0f;
    m_checksDistance = m_blend < 1.0f;
}

void CameraControllerManager::Deactivate(CameraController* controller, f32 time)
{
    Entry* entry = FindEntry(controller);
    if (entry)
        entry->m_order = 0;
    entry = GetCurrentEntry();
    if (entry && entry->m_controller == controller)
        ActivateNext(time, entry);
}

CameraControllerManager::Entry* CameraControllerManager::GetCurrentEntry()
{
    for (u32 i = 0; i < m_entries.GetSize(); ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.IsCurrent())
            return &entry;
    }
    return NULL;
}

CameraController* CameraControllerManager::GetCurrent()
{
    Entry* entry = GetCurrentEntry();
    return entry ? entry->m_controller : NULL;
}

void CameraControllerManager::RemoveModifier(CameraModifierComponent* modifier)
{
    s32 i = m_modifiers.Find(modifier);
    if (i > -1)
    {
        m_modifiers.RemoveAt(i);
        m_modifiersChanged = 1;
    }
    i = m_activeModifiers.Find(modifier);
    if (i > -1)
        m_activeModifiers.RemoveAt(i);
}

void CameraControllerManager::AddModifier(CameraModifierComponent* modifier)
{
    if (m_modifiers.Find(modifier) == -1)
    {
        m_modifiers.Add(modifier);
        m_modifiersChanged = 1;
    }
}

inline void CameraControllerManager::RemoveLostSubjects()
{
    for (u32 i = 0; i < m_subjects.GetSize();)
    {
        if (!m_subjects[i].m_object.GetValid())
        {
            m_subjects.RemoveAt(i);
            m_subjectsChanged = 1;
        }
        else
            ++i;
    }
}

inline s32 CameraControllerManager::FindSubject(ObjectReference object) const
{
    const ObjectReference x(object);
    for (u32 i = 0; i < m_subjects.GetSize(); ++i)
    {
        if (m_subjects[i].m_object == x)
            return i;
    }
    return -1;
}

void CameraControllerManager::AddSubject(ObjectReference object, f32 time, bbool isAlwaysShown, bbool teleport, u32 unk10)
{
    RemoveLostSubjects();
    if (FindSubject(object) == -1)
    {
        m_subjects.Add(CameraSubject(object, time, isAlwaysShown, unk10));
        if (m_subjects.GetSize() == 1)
        {
            m_subjectsReset = 1;
            if (teleport)
            {
                Pickable* pickable = static_cast<Pickable*>(object.GetValid());
                if (pickable)
                    Restart(pickable->GetPosition());
            }
        }
        m_subjectsChanged = 1;
    }
}

void CameraControllerManager::ClearSubjects()
{
    m_subjects.Clear();
    m_subjectsChanged = 1;
}

void CameraControllerManager::RemoveSubject(ObjectReference object)
{
    s32 i = FindSubject(object);
    if (i >= 0)
    {
        if (m_subjects[i].m_isAlwaysShown && CountSubjects() == 1)
        {
            ClearSubjects();
            return;
        }
        m_subjects.RemoveAt(i);
        m_subjectsChanged = 1;
    }
    RemoveLostSubjects();
}

u32 CameraControllerManager::CountSubjects() const
{
    u32 count = 0;
    for (u32 i = 0; i < m_subjects.GetSize(); ++i)
    {
        if (m_subjects[i].m_isAlwaysShown)
            ++count;
    }
    return count;
}

bbool CameraControllerManager::IsActive(CameraController* controller)
{
    if (controller->IsAlwaysActive())
        return 1;
    Actor* actor = controller->GetActor();
    if (actor)
    {
        World* world = actor->GetWorld();
        if (world && world->IsActive())
            return 1;
    }
    return 0;
}

void CameraControllerManager::UpdateModifiers()
{
    if (m_modifiersChanged)
    {
        m_modifiersChanged = 0;
        m_activeModifiers.Clear();
        for (u32 i = 0; i < m_modifiers.GetSize(); ++i)
        {
            CameraModifierComponent* modifier = m_modifiers[i];
            m_activeModifiers.Add(modifier);
        }
    }
}

void CameraControllerManager::UpdateSubjects()
{
    if (m_subjectsChanged)
    {
        m_subjectsChanged = 0;
        m_subjectsUpdated = 1;
        m_activeSubjects.Clear();
        for (u32 i = 0; i < m_subjects.GetSize(); ++i)
        {
            const CameraSubject& subject = m_subjects[i];
            Pickable* pickable = static_cast<Pickable*>(subject.m_object.Get());
            if (pickable)
            {
                if (subject.m_isAlwaysShown)
                    m_activeSubjects.Add(subject);
                else
                {
                    World* world = pickable->GetWorld();
                    if (world && world->IsActive())
                        m_activeSubjects.Add(subject);
                }
            }
        }
    }
}

void CameraControllerManager::ApplyModifiers(CameraView& view)
{
    const CameraModifierComponent* modifier
        = FindModifier(Aabb(reinterpret_cast<const Vec2&>(view.m_position)), view.m_position.m_z);
    if (modifier)
    {
        view.m_distance = modifier->GetDistance();
        view.m_position.m_z += view.m_distance;
        view.m_fieldOfView = modifier->GetFieldOfView();
        if (modifier->HasLimits())
        {
            Aabb limits = modifier->GetLimits();
            if (!modifier->HasLeftLimit())
                limits.SetLeft(-FLT_MAX);
            if (!modifier->HasRightLimit())
                limits.SetRight(FLT_MAX);
            if (!modifier->HasBottomLimit())
                limits.SetBottom(-FLT_MAX);
            if (!modifier->HasTopLimit())
                limits.SetTop(FLT_MAX);
            ApplyLimits(limits, view.m_distance, view);
        }
    }
    else
        view.m_position.m_z += view.m_distance;
}

void CameraControllerManager::ApplyLimits(const Aabb& limits, f32 distance, CameraView& view)
{
    Aabb area;
    GetVisibleArea(area, distance);
    f32 missingWidth = FLT_MAX, missingHeight = FLT_MAX;
    f32 slope = AbsSingle(tan(0.5f * m_view.m_fieldOfView));
    if (area.GetWidth() > limits.GetWidth())
    {
        view.m_position.m_x = limits.GetCenter().m_x;
        missingWidth = limits.GetWidth() - area.GetWidth();
    }
    if (area.GetHeight() > limits.GetHeight())
    {
        view.m_position.m_y = limits.GetCenter().m_y;
        missingHeight = limits.GetHeight() - area.GetHeight();
    }
    if (FLT_MAX != missingWidth || FLT_MAX != missingHeight)
    {
        f32 change = 0.5f * Min(missingWidth / m_aspectRatio, missingHeight) / slope;
        view.m_position.m_z += change;
        GetVisibleArea(area, distance + change);
    }
    if (FLT_MAX == missingWidth)
    {
        if (area.GetMin().m_x < limits.GetMin().m_x)
            view.m_position.m_x += limits.GetMin().m_x - area.GetMin().m_x;
        else if (area.GetMax().m_x > limits.GetMax().m_x)
            view.m_position.m_x += limits.GetMax().m_x - area.GetMax().m_x;
    }
    if (FLT_MAX == missingHeight)
    {
        if (area.GetMin().m_y < limits.GetMin().m_y)
            view.m_position.m_y += limits.GetMin().m_y - area.GetMin().m_y;
        else if (area.GetMax().m_y > limits.GetMax().m_y)
            view.m_position.m_y += limits.GetMax().m_y - area.GetMax().m_y;
    }
}

void CameraControllerManager::GetVisibleArea(Aabb& area, f32 distance)
{
    f32 slope = tan(0.5f * m_view.m_fieldOfView);
    Vec2 size;
    size.m_y = AbsSingle(distance * slope);
    size.m_x = m_aspectRatio * size.m_y;
    area.SetMin(reinterpret_cast<const Vec2&>(m_view.m_position) - size);
    area.SetMax(reinterpret_cast<const Vec2&>(m_view.m_position) + size);
}

void CameraControllerManager::UpdateVisibleArea()
{
    f32 distance = m_view.m_distance;
    f32 slope = tan(0.5f * m_view.m_fieldOfView);
    Vec2 size;
    size.m_y = AbsSingle(distance * slope);
    size.m_x = m_aspectRatio * size.m_y;
    const Vec2& position = reinterpret_cast<const Vec2&>(m_view.m_position);
    Vec2 min = position - size, max = position + size;
    m_visibleArea.SetMin(min);
    m_visibleArea.SetMax(max);
}

void CameraControllerManager::OnRegisterSubject(EventRegisterCameraSubject* event)
{
    if (event->GetAction() != EventRegisterCameraSubject::Action_None)
    {
        ObjectReference object = event->GetObject();
        Actor* actor = DynamicCast<Actor>(static_cast<BaseObject*>(object.Get()), Actor::c_id);
        if (actor)
        {
            if (event->GetAction() == EventRegisterCameraSubject::Action_Add)
                AddSubject(actor->GetHandle(), event->GetTime(), 0, 0, 1);
            else
                RemoveSubject(actor->GetHandle());
        }
    }
    if (event->GetChildAction() != EventRegisterCameraSubject::Action_None)
    {
        Actor* sender = DynamicCast<Actor>(static_cast<BaseObject*>(event->GetSenderReference().Get()), Actor::c_id);
        if (sender)
        {
            LinkComponent* links = sender->GetComponent<LinkComponent>();
            if (links)
            {
                LinkComponent::Iterator i(links, 1);
                if (event->GetChildAction() == EventRegisterCameraSubject::Action_Add)
                {
                    while (Actor* actor = i.GetNext())
                        AddSubject(actor->GetHandle(), event->GetTime(), 0, 0, 1);
                }
                else
                {
                    while (Actor* actor = i.GetNext())
                        RemoveSubject(actor->GetHandle());
                }
            }
        }
    }
}

void CameraControllerManager::RestoreSaved(f32 time)
{
    if (m_saved.IsCurrent())
    {
        m_blend = time;
        m_saved.m_target = 0.0f;
        if (m_saved.m_subjects.GetSize())
        {
            m_subjects = m_saved.m_subjects;
            m_saved.m_subjects.Clear();
            m_subjectsChanged = 1;
            TeleportToSaved();
        }
        ActivateNext(time, NULL);
    }
}

void CameraControllerManager::TeleportToSaved()
{
    Vec3 position = m_saved.m_view.m_position - m_view.m_distance * Vec3::c_front;
    u32 count = m_entries.GetSize();
    for (u32 i = 0; i < count; ++i)
    {
        CameraController* controller = m_entries[i].m_controller;
        if (controller)
            controller->Teleport(position);
    }
    m_wasReset = 1;
    m_subjectsReset = 1;
}

void CameraControllerManager::UpdateSavedWeight()
{
    m_saved.UpdateWeight(m_blend);
}

CameraModifierComponent* CameraControllerManager::FindModifier(const Aabb& area, f32 depth)
{
    CameraModifierComponent* found = NULL;
    s32 priority = CameraModifierComponent::c_minPriority;
    for (u32 i = 0; i < m_activeModifiers.GetSize(); ++i)
    {
        CameraModifierComponent* modifier = m_activeModifiers[i];
        s32 newPriority = modifier->GetPriority();
        if (newPriority < priority)
            continue;
        if (!modifier->IsEverywhere() && !area.Intersects(modifier->GetArea()))
            continue;
        if (newPriority == priority && found)
        {
            f32 oldDifference = AbsSingle(found->GetActor()->GetDepth() - depth);
            f32 difference = AbsSingle(modifier->GetActor()->GetDepth() - depth);
            if (difference < oldDifference)
                found = modifier;
        }
        else
        {
            priority = newPriority;
            found = modifier;
        }
    }
    return found;
}

bbool CameraControllerManager::GetUnk58(Vec2& result, const Vec3& position)
{
    UpdateModifiers();
    const CameraModifierComponent* modifier = FindModifier(Aabb(reinterpret_cast<const Vec2&>(position)), position.m_z);
    if (!modifier)
        return 0;
    result = modifier->GetUnk58();
    return 1;
}

CameraControllerManager::Entry* CameraControllerManager::FindEntry(CameraController* controller)
{
    for (u32 i = 0; i < m_entries.GetSize(); ++i)
    {
        Entry& entry = m_entries[i];
        if (entry.m_controller == controller)
            return &entry;
    }
    return NULL;
}

}  // namespace engine

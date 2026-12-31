#include "Actor.h"

#include "Engine.h"
#include "LinkComponent.h"
#include "ResourceManager.h"
#include "ObjectStates.h"
#include "Scene.h"
#include "Serializer.h"
#include "SubSceneActor.h"
#include "Thread.h"
#include "World.h"
#include "WorldManager.h"

namespace engine {

// Most actors are in one block of memory
class Actor::Pool {
public:
    static const u32 c_count = 10000;
    static const u32 c_none = 0xFFFFFFFF;

    void* operator new(size_t size) { return engine::Allocate(size, MemoryId_Actor); }

    Pool() : m_free(c_none)
    {
        m_mutex.Init();
    }
    void Init()
    {
        m_slots.Reserve(c_count);
        Slot slot;
        for (u32 i = 0; i < c_count - 1; ++i)
        {
            m_slots.push_back(slot);
            m_slots[m_slots.size() - 1].m_next = i + 1;
        }
        m_slots.push_back(slot);
        m_slots.back().m_next = c_none;
        m_free = 0;
    }
    ~Pool() { m_mutex.Shutdown(); }

    void* Allocate()
    {
        ScopedLock lock(m_mutex);
        if (m_free == c_none)
            return NULL;
        Slot* slot = &m_slots[m_free];
        m_free = slot->m_next;
        return slot;
    }
    bbool Free(void* p)
    {
        ScopedLock lock(m_mutex);
        if (!Contains(p))
            return 0;
        Slot* slot = static_cast<Slot*>(p);
        slot->m_next = m_free;
        m_free = slot - &m_slots[0];
        return 1;
    }

private:
    struct Slot {
        u32 m_next;
        u32 m_data[sizeof(Actor) / 4 - 1];
    };

    bbool Contains(const void* p) const { return p >= m_slots.begin() && p < m_slots.end(); }

    Vector<Slot> m_slots;
    u32 m_free;
    Mutex m_mutex;
};

Actor::Pool* Actor::s_pool;

// Only code that the linker removed used these: some tool must have converted
// old actors
static SmallVector<u32, 1, 5> s_convertedObjects;

const char* GetLegacyConvertedDataFolder() { return "cache/legacyconverteddata"; }

void Actor::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Actor::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Pickable::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if ((flags & 0x80) && !(serializer.m_flags & Serializer::Flag_Unk4))
        UnbindRuntime();
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializePath(NULL, m_templatePath);
        if ((flags & 0x1800) && !(serializer.m_flags & Serializer::Flag_Unk4))
            Pickable::Unk18();
        if ((flags & 0xC0) && !(serializer.m_flags & Serializer::Flag_Unk4))
            UpdateTemplatePath();
        if (!(flags & 0x1800))
            SerializeOptional(serializer, m_binding, flags);
        serializer.EndCondition();
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0x60CF))
    {
        ObjectFactory* factory = &g_engine.m_unk80->m_componentFactory;
        SerializeObjects(serializer, m_components, factory, flags);
    }
    serializer.EndCondition();
}

void Actor::CreatePool()
{
    s_pool = new Pool;
    s_pool->Init();
}

void Actor::DestroyPool()
{
    delete s_pool;
    s_pool = NULL;
}

void* Actor::operator new(size_t size)
{
    void* p = s_pool->Allocate();
    return !p ? Allocate(size, MemoryId_Actor) : p;
}

void* Actor::operator new(size_t size, void* p) { return p; }

void Actor::operator delete(void* p)
{
    if (p)
    {
        if (!s_pool->Free(p))
            Free(p);
    }
}

Actor* Actor::New() { return new Actor; }

Actor::Actor()
    : EventSender("", 1), m_unkC4_0(0), m_linkCapturesEvents(0), m_componentsActive(0), m_componentsLoaded(0),
      m_componentsStarted(0), m_sentToLink(0), m_noTemplate(0), m_binding(NULL), m_link(NULL)
{
    m_children.SetOwner(this);
}

Actor::~Actor()
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
    {
        delete m_components[i];
        m_components[i] = NULL;
    }
}

void Actor::Unload(bbool unk)
{
    ClearComponents(1, 1);
    m_lists.clear();
    if (unk)
        m_linkCapturesEvents = 0;
    Pickable::Unload(unk);
    Unbind();
    if (!unk)
        UnbindChildren(0);
}

void Actor::UnbindRuntime()
{
    if (m_binding && m_binding->IsRuntime())
        Unbind();
}

void Actor::Remove()
{
    if (m_isRemoving)
        return;
    if (m_isRemoved || !m_scene || Unk48())
    {
        m_isRemoving = 1;
        GetWorldManager()->Remove(this, 0);
    }
    else
    {
        m_children.OnParentRemoved();
        Unbind();
        UnbindChildren(0);
        Pickable::Remove();
    }
}

void Actor::UpdateTemplatePath()
{
    Path path = g_engine.m_unkF4->Unk241AA4(m_templatePath);
    m_templatePath = path;
}

void Actor::LoadTemplate()
{
    m_template = g_engine.m_resources->GetTemplate<ActorTemplate>(m_templatePath, GetHandle());
}

void Actor::Load(u32 mode)
{
    Pickable::Load(mode);
    CreateComponents();
    if (m_noTemplate)
        return;
    if (m_template && m_template->GetUnk5C())
        SetUpdateMode(0);
    InitComponents(mode);
    BindToParent(mode);
    LoadComponents(mode);
    Actor* parent = GetParent();
    if (parent)
        parent->AddToBounds(m_bounds);
    if (m_template ? m_template->IsHidden() : 0)
        m_enabled = 0;
    else
        m_enabled = 1;
}

void Actor::Start(bbool unk)
{
    Pickable::Start(unk);
    if (m_template)
    {
        for (u32 i = 0; i < m_components.size(); ++i)
            m_components[i]->Start();
        m_componentsStarted = 1;
    }
}

void Actor::Stop(bbool unk)
{
    if (m_template && m_componentsStarted)
    {
        for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++i)
            (*i)->Stop();
        m_componentsStarted = 0;
    }
    Pickable::Stop(unk);
    Unbind();
    if (!unk)
        UnbindChildren(0);
}

void Actor::CreateComponents()
{
    if (!m_template)
    {
        for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++i)
        {
            if (*i)
                (*i)->SetActor(this);
        }
        m_noTemplate = 1;
    }
    else
        CreateComponents(m_template);
}

void Actor::BindToParent(u32 mode)
{
    ActorBinding* binding = m_binding;
    if (binding)
    {
        Actor* parent = static_cast<Actor*>(FindObject(&binding->GetPath()));
        if (parent)
            parent->m_children.Add(this, 1);
        else
        {
            String8 text;
            binding->GetPath().GetText(text);
        }
    }
    for (u32 i = 0; i < m_children.GetCount(); ++i)
    {
        Actor* child = m_children.Get(i);
        m_children.UpdateChild(child, child->m_binding, 0);
        child->Pickable::SetPosition(child->m_position, 1, 0, 0);
        child->SetAngle(child->m_angle, 1, 0);
    }
}

void Actor::InitComponents(u32 mode)
{
    if (m_components.size())
    {
        Vector<ActorComponentTemplate*>::Iterator componentTemplate = m_template->GetComponents().begin();
        for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++i, ++componentTemplate)
        {
            ActorComponent* component = *i;
            ActorComponentTemplate* x = *componentTemplate;
            if (component && x)
            {
                component->SetTemplate(x);
                component->SetActor(this);
            }
        }
    }
}

void Actor::LoadComponents(u32 mode)
{
    if (m_components.size())
    {
        Vector<ActorComponentTemplate*>::Iterator componentTemplate = m_template->GetComponents().begin();
        for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++componentTemplate)
        {
            ActorComponent* component = *i;
            ActorComponentTemplate* x = *componentTemplate;
            if (component && x)
            {
                component->Load(mode);
                if (!m_linkCapturesEvents)
                {
                    if (DynamicCast<LinkComponent>(component, LinkComponent::c_id))
                    {
                        LinkComponent* link = static_cast<LinkComponent*>(component);
                        if (link->GetTemplate())
                            m_linkCapturesEvents = link->GetTemplate()->CapturesEvents();
                    }
                }
                ++i;
            }
            else
                m_components.erase(i);
        }
        m_componentsLoaded = 1;
    }
}

void Actor::AddComponent(ActorComponent* component)
{
    if (component)
    {
        m_components.push_back(component);
        component->SetActor(this);
    }
}

void Actor::ClearComponents(bbool destroy, bbool unload)
{
    if (unload && m_componentsLoaded)
    {
        for (u32 i = 0; i < m_components.size(); ++i)
            m_components[i]->Unload();
    }
    if (destroy)
    {
        for (u32 i = 0; i < m_components.size(); ++i)
        {
            RemoveListener(m_components[i]);
            delete m_components[i];
            m_components[i] = NULL;
        }
    }
    m_components.clear();
    m_componentsLoaded = 0;
}

void Actor::Update(f32 time)
{
    if (m_boundsChanged)
        SetBounds(Aabb(reinterpret_cast<const Vec2&>(m_position)));
    for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++i)
    {
        ActorComponent* component = *i;
        if (component->NeedsUpdate())
            component->Update(time);
    }
    m_children.Update(time);
    m_boundsChanged = 0;
}

void Actor::Draw(void* unk)
{
    for (Vector<ActorComponent*>::Iterator i = m_components.begin(); i != m_components.end(); ++i)
    {
        ActorComponent* component = *i;
        if (component && component->NeedsDraw())
            component->Draw(unk);
    }
}

void Actor::Activate()
{
    Pickable::Activate();
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Activate();
    m_componentsActive = 1;
    m_children.Activate();
    if (m_binding)
        m_binding->OnActivate(this);
}

void Actor::Deactivate()
{
    if (m_binding)
        m_binding->OnDeactivate(this);
    m_children.Deactivate();
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Deactivate();
    m_componentsActive = 0;
    Pickable::Deactivate();
}

void Actor::Unk60()
{
    Pickable::Unk60();
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk64();
}

void Actor::Unk64()
{
    Pickable::Unk64();
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk68();
}

f32 Actor::GetRadius()
{
    PhysComponent* component = GetComponent<PhysComponent>();
    if (component)
        return component->GetRadius();
    return 0.0f;
}

void Actor::Unk6C()
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk8C();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk90();
    Pickable::Unk6C();
}

void Actor::Unk70()
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk88();
}

// The position is that of the middle
Vec3 Actor::GetFoot()
{
    Vec2 direction;
    SinCos(direction.m_x, direction.m_y, GetAngle());
    Vec2 up = GetNormal(direction);
    Vec2 position(m_position.m_x, m_position.m_y);
    position = position - up * GetRadius();
    const f32 depth = m_position.m_z;
    return Vec3(position.m_x, position.m_y, depth);
}

bbool Actor::BeginSending(GameEvent* event)
{
    if (m_isRemoving)
        return 0;
    EventTeleport* teleport = DynamicCast<EventTeleport>(event, EventTeleport::c_id);
    if (teleport)
    {
        if (teleport->HasTransform())
        {
            Pickable::MoveTo(teleport->GetPosition());
            TurnTo(teleport->GetAngle());
            if (teleport->IsReset())
            {
                ResetComponents();
            }
        }
    }
    else
    {
        EventPause* pause = DynamicCast<EventPause>(event, EventPause::c_id);
        if (pause)
        {
            if (pause->IsPaused())
                m_enabled = 0;
            else
                m_enabled = 1;
        }
    }
    if (m_linkCapturesEvents)
        m_link = GetComponent<LinkComponent>();
    else
        m_link = NULL;
    m_sentToLink = 0;
    return 1;
}

bbool Actor::CanSendTo(GameEvent* event, EventListener* listener)
{
    if (listener == m_link)
        m_sentToLink = 1;
    return 1;
}

void Actor::EndSending(GameEvent* event)
{
    EventQueryPosition* query = DynamicCast<EventQueryPosition>(event, EventQueryPosition::c_id);
    if (query && query->IsQuestion() && !query->IsAnswered())
    {
        query->SetPosition(m_position);
        query->SetAngle(m_angle);
        query->SetScale(m_scale);
    }
    if (!m_sentToLink && m_linkCapturesEvents && m_link)
        m_link->Send(event, 0);
}

void Actor::Reload()
{
    ObjectStates::State* state = g_engine.m_states->Find(this);
    if (state && state->m_initial)
    {
        state->m_initial->StartReading();
        BinarySerializer serializer;
        serializer.Init(state->m_initial, 0, NULL);
        Serialize(serializer, 0x4);
    }
    OnReload();
}

void Actor::OnReload()
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->OnReload();
}

void Actor::SaveState(SavedState& state, bbool unk1, bbool unk2)
{
    state.m_actor = this;
    state.m_enabled = m_enabled;
    state.m_unk4_2 = unk1;
    state.m_unk4_1 = unk2;
}

void Actor::RestoreState(SavedState& state, u32 mode)
{
    Unk315C4C(0);
    state.m_children = m_children.GetAll();
    if (m_isSaved)
    {
        ObjectStates::State* saved = g_engine.m_states->Find(this);
        if (saved)
        {
            Archive* archive = saved->m_saved;
            archive->StartReading();
            BinarySerializer serializer;
            serializer.Init(archive, 0, NULL);
            Serialize(serializer, 0x40);
        }
    }
    if (!state.m_unk4_2)
        Prepare(state.m_enabled, mode);
}

void Actor::Unk14D61C()
{
    if (m_isSaved)
    {
        if (g_engine.m_states->Contains(this))
        {
            g_engine.m_states->Unk1C3318(this);
            g_engine.m_states->Unk1C2CC8(this);
        }
        m_children.Unk1520F4();
    }
}

// Makes the components be those of the template, in the same order
void Actor::CreateComponents(const ActorTemplate* actorTemplate)
{
    Vector<ActorComponent*>::Iterator i = m_components.begin();
    while (i != m_components.end())
    {
        if (!*i)
            m_components.erase(i);
        else
            ++i;
    }

    const Vector<ActorComponentTemplate*>& templates = actorTemplate->GetComponents();
    u32 count = templates.size();
    for (u32 j = 0; j < count; ++j)
    {
        // There may be only one of each kind
        const ActorComponentTemplate* x = templates[j];
        u32 found = 0;
        i = m_components.begin();
        while (i != m_components.end())
        {
            ActorComponent* component = *i;
            if (component && x && component->GetClassId() == x->GetComponentId())
            {
                ++found;
                if (found > 1)
                {
                    delete component;
                    m_components.erase(i);
                }
                else
                    ++i;
            }
            else
                ++i;
        }
    }

    i = m_components.begin();
    while (i != m_components.end())
    {
        ActorComponent* component = *i;
        bbool found = 0;
        for (u32 j = 0; j < count; ++j)
        {
            const ActorComponentTemplate* x = templates[j];
            if (component && x && component->GetClassId() == x->GetComponentId())
            {
                found = 1;
                break;
            }
        }
        if (!found && component)
        {
            delete component;
            m_components.erase(i);
        }
        else
            ++i;
    }

    for (u32 j = 0; j < count; ++j)
    {
        const ActorComponentTemplate* x = templates[j];
        if (x)
        {
            u32 id = x->GetComponentId();
            bbool found = 0;
            for (u32 k = j; k < m_components.size(); ++k)
            {
                ActorComponent* component = m_components[k];
                if (component && id == component->GetClassId())
                {
                    found = 1;
                    if (k != j)
                    {
                        if (j >= m_components.size())
                            m_components.resize(j + 1);
                        ActorComponent* other = m_components[j];
                        m_components[j] = component;
                        m_components[k] = other;
                    }
                    break;
                }
            }
            if (!found)
            {
                ActorComponent* component = x->CreateComponent();
                if (j >= m_components.size())
                    m_components.push_back(component);
                else
                {
                    u32 k = 0;
                    for (Vector<ActorComponent*>::Iterator at = m_components.begin(); at != m_components.end(); ++at, ++k)
                    {
                        if (k == j)
                        {
                            m_components.insert(at, component);
                            break;
                        }
                    }
                }
            }
        }
    }
}

void Actor::Bind(bbool isRuntime, Actor* parent, u32 type, u32 typeValue, bbool useParentFlip, u32 scaleMode,
                 bbool removeWithParent, u32 unk)
{
    if (parent)
    {
        ActorBinding* binding = new (MemoryId_Game) ActorBinding;
        binding->SetRuntime(isRuntime);
        binding->SetType(type, typeValue);
        binding->SetUseParentFlip(useParentFlip);
        binding->SetScaleMode(scaleMode);
        binding->SetRemoveWithParent(removeWithParent);
        Vec3 position;
        f32 angle;
        if (parent->m_children.GetLocalPlace(binding, GetPosition(), GetAngle(), position, angle))
        {
            binding->SetInitialAngle(angle);
            binding->SetAngle(angle);
            binding->SetInitialPosition(position);
            binding->SetPosition(position);
            const Vec2 scale = m_scale;
            binding->SetInitialScale(scale);
            binding->SetScale(scale);
            MakePath(this, parent, &binding->GetPath());
            if (binding->GetPath().GetName().IsEmpty())
                FindName(parent, &binding->GetPath());
            SetBinding(binding, unk);
            parent->m_children.UpdateChild(this, binding, 0);
            UpdateTransform();
        }
        else
            delete binding;
    }
}

void Actor::SetBinding(ActorBinding* binding, u32 unk)
{
    Unbind();
    m_binding = binding;
    if (binding)
    {
        Pickable* object;
        if (binding->GetPath().IsAbsolute())
            object = Find(&binding->GetPath());
        else
            object = FindObject(&binding->GetPath());
        if (object)
        {
            Actor* parent = DynamicCast<Actor>(object, Actor::c_id);
            if (parent)
                parent->m_children.Add(this, 0);
        }
    }
}

void Actor::Unbind()
{
    if (m_binding)
    {
        Actor* parent = static_cast<Actor*>(m_binding->GetParent().Get());
        if (parent)
            parent->m_children.Remove(this);
    }
    delete m_binding;
    m_binding = NULL;
}

void Actor::UnbindChildren(bbool runtimeOnly)
{
    if (runtimeOnly)
    {
        Vector<ObjectReference> children(m_children.GetAll());
        u32 count = children.size();
        for (u32 i = 0; i < count; ++i)
        {
            Actor* child = static_cast<Actor*>(children[i].Get());
            if (child && child->m_binding->IsRuntime())
                m_children.Remove(child);
        }
    }
    else
        m_children.UnbindAll();
}

void Actor::UpdateInParent()
{
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
            parent->m_children.UpdateChild(this, m_binding, 0);
    }
}

void Actor::UpdateChildren()
{
    for (u32 i = 0; i < m_children.GetCount(); ++i)
    {
        Actor* child = m_children.Get(i);
        m_children.UpdateChild(child, child->m_binding, 0);
        child->Pickable::SetPosition(child->m_position, 1, 0, 0);
        child->SetAngle(child->m_angle, 1, 0);
    }
}

void Actor::OnScaleChanged(const Vec2& scale)
{
    Vec2 own(m_scale);
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->OnScaleChanged(scale, own);
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
            m_binding->SetScale(GetScale() / parent->GetScale());
    }
}

void Actor::OnDepthChanged(f32 depth)
{
    if (m_template)
    {
        f32 position = m_position.m_z;
        u32 count = m_components.size();
        for (u32 i = 0; i < count; ++i)
            m_components[i]->OnDepthChanged(depth, position);
    }
}

void Actor::Unk84()
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unk74();
}

Vec3 Actor::GetInitialScenePosition(bbool inScene) const
{
    if (inScene)
    {
        if (m_binding)
        {
            Actor* parent = GetParent();
            if (parent)
            {
                Vec3 position;
                f32 angle;
                if (parent->m_children.GetScenePlace(m_binding, m_binding->GetInitialPosition(), m_binding->GetInitialAngle(), position, angle))
                    return position;
            }
        }
        Vec3 initial(m_initialPosition.m_x, m_initialPosition.m_y, m_initialDepth);
        Vec2 position(reinterpret_cast<const Vec2&>(initial));
        f32 depth = initial.m_z;
        if (m_scene)
        {
            Pickable* holder = m_scene->GetHolder();
            if (holder)
            {
                Vec3 origin = holder->GetPosition();
                f32 angle = holder->GetAngle();
                if (holder->IsFlipped())
                    position.m_x = -position.m_x;
                position.m_x *= holder->GetScale().m_x;
                position.m_y *= holder->GetScale().m_y;
                position = Rotate(position, GetDirection(angle)) + reinterpret_cast<const Vec2&>(origin);
                depth += origin.m_z;
            }
            else
            {
                const World* world = m_scene->GetWorld();
                f32 angle = world->GetAngle();
                if (world->IsFlipped())
                    position.m_x = -position.m_x;
                position.m_x *= world->GetScale().m_x;
                position.m_y *= world->GetScale().m_y;
                position = Rotate(position, GetDirection(angle)) + reinterpret_cast<const Vec2&>(world->GetPosition());
                depth += world->GetPosition().m_z;
            }
        }
        return Vec3(position.m_x, position.m_y, depth);
    }
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
        {
            Vec3 position;
            f32 angle;
            if (parent->m_children.GetInitialScenePlace(m_binding, m_binding->GetInitialPosition(), m_binding->GetInitialAngle(), position, angle))
                return position;
        }
    }
    return Pickable::GetInitialScenePosition();
}

void Actor::SetPosition(const Vec3& x, bbool unk)
{
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
        {
            Vec3 position;
            f32 angle;
            bbool found;
            if (unk)
                found = parent->m_children.GetLocalPlace(m_binding, x, GetAngle(), position, angle);
            else
                found = parent->m_children.GetInitialLocalPlace(m_binding, x, GetAngle(), position, angle);
            if (found)
                m_binding->SetInitialPosition(position);
        }
    }
    Pickable::SetPosition(x, unk, 0, 0);
}

void Actor::MoveTo(const Vec3& x)
{
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
        {
            Vec3 position;
            f32 angle;
            if (parent->m_children.GetLocalPlace(m_binding, x, GetAngle(), position, angle))
                m_binding->SetPosition(position);
        }
    }
    Pickable::MoveTo(x);
}

f32 Actor::GetInitialSceneAngle(bbool inScene) const
{
    if (inScene)
    {
        if (m_binding)
        {
            Actor* parent = GetParent();
            if (parent)
            {
                Vec3 position;
                f32 angle;
                if (parent->m_children.GetScenePlace(m_binding, m_binding->GetInitialPosition(), m_binding->GetInitialAngle(), position, angle))
                    return angle;
            }
        }
        f32 angle = m_initialAngle;
        if (m_scene)
        {
            Pickable* holder = m_scene->GetHolder();
            if (holder)
            {
                if (holder->IsFlipped())
                    angle = -angle;
                return angle + holder->GetAngle();
            }
            const World* world = m_scene->GetWorld();
            if (world->IsFlipped())
                angle = -angle;
            angle += world->GetAngle();
        }
        return angle;
    }
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
        {
            Vec3 position;
            f32 angle;
            if (parent->m_children.GetInitialScenePlace(m_binding, m_binding->GetInitialPosition(), m_binding->GetInitialAngle(), position, angle))
                return angle;
        }
    }
    return Pickable::GetInitialSceneAngle();
}

Vec3 Actor::GetInitialLocalPosition() const
{
    if (m_binding)
        return m_binding->GetInitialPosition();
    return Vec3(m_initialPosition.m_x, m_initialPosition.m_y, m_initialDepth);
}

Vec3 Actor::GetLocalPosition() const
{
    if (m_binding)
        return m_binding->GetPosition();
    Vec3 position = GetScenePosition();
    return position;
}

void Actor::SetLocalPosition(const Vec3& x)
{
    if (m_binding)
    {
        m_binding->SetPosition(x);
        UpdateInParent();
    }
    else
    {
        Vec3 position(x);
        SetScenePosition(Vec3(position));
    }
}

void Actor::SetLocalPosition(const Vec2& x)
{
    if (m_binding)
    {
        m_binding->SetPosition(x);
        UpdateInParent();
    }
    else
        SetScenePosition(Vec2(x));
}

f32 Actor::GetInitialLocalAngle() const
{
    if (m_binding)
        return m_binding->GetInitialAngle();
    return m_initialAngle;
}

void Actor::SetLocalAngle(f32 x)
{
    if (m_binding)
        m_binding->SetAngle(x);
    else
        SetSceneAngle(x);
}

Vec2 Actor::GetInitialLocalScale() const
{
    if (m_binding && m_binding->HasOwnScale())
        return m_binding->GetInitialScale();
    return m_initialScale;
}

Vec2 Actor::GetLocalScale() const
{
    if (m_binding && m_binding->HasOwnScale())
        return m_binding->GetScale();
    return m_scale;
}

void Actor::SetLocalScale(const Vec2& x)
{
    if (m_binding && m_binding->HasOwnScale())
        m_binding->SetScale(x);
    else
        SetScale(Vec2(x));
}

void Actor::GetSceneTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const
{
    if (m_binding)
    {
        Actor* parent = GetParent();
        if (parent)
        {
            Vec3 place;
            f32 placeAngle;
            if (parent->m_children.GetScenePlace(m_binding, m_binding->GetInitialPosition(), m_binding->GetInitialAngle(), place, placeAngle))
            {
                position = place;
                angle = placeAngle;
                scale = m_initialScale;
                flip = m_initialFlip;
                if (m_scene)
                {
                    const Pickable* holder = m_scene->GetHolder();
                    const World* world = m_scene->GetWorld();
                    if (holder)
                    {
                        Vec3 holderPosition;
                        f32 holderAngle;
                        bbool holderFlip;
                        Vec2 holderScale;
                        holder->GetSceneTransform(holderPosition, holderAngle, holderFlip, holderScale);
                        if (holderFlip)
                            flip = !flip;
                        scale = scale * holderScale;
                    }
                    else if (world)
                    {
                        if (world->IsFlipped())
                            flip = !flip;
                        scale = scale * world->GetScale();
                    }
                }
                return;
            }
        }
    }
    Pickable::GetSceneTransform(position, angle, flip, scale);
}

void Actor::GetBaseTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const
{
    if (GetBinding())
    {
        Actor* parent = GetParent();
        if (parent)
        {
            parent->m_children.GetBasePlace(m_binding, position, angle);
            return;
        }
    }
    Pickable::GetBaseTransform(position, angle, flip, scale);
}

bbool Actor::Unk48()
{
    for (u32 i = 0; i < m_components.size(); ++i)
    {
        if (m_components[i]->Unk3C())
            return 1;
    }
    return 0;
}

void ActorTemplate::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ActorTemplate::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    TemplatePickable::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_unk54);
    serializer.SerializeS32(NULL, m_isHidden);
    serializer.SerializeS32(NULL, m_unk5C);
    ObjectFactory* factory = &g_engine.m_unk80->m_componentTemplateFactory;
    SerializeObjects(serializer, m_components, factory, flags);
}

ActorTemplate::ActorTemplate() : m_unk54(0), m_isHidden(0), m_unk5C(0) {}

ActorTemplate::~ActorTemplate()
{
    if (!IsInBlock())
    {
        u32 count = m_components.size();
        for (u32 i = 0; i < count; ++i)
            delete m_components[i];
        m_components.clear();
    }
}

bbool ActorTemplate::Load(bbool unk)
{
    bbool result = TemplatePickable::Load(unk);
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
    {
        ActorComponentTemplate* component = m_components[i];
        if (component)
        {
            component->SetActorTemplate(this);
            component->Load(unk);
        }
    }
    return result;
}

void ActorTemplate::Unload(bbool unk)
{
    u32 count = m_components.size();
    for (u32 i = 0; i < count; ++i)
        m_components[i]->Unload(unk);
    TemplatePickable::Unload(unk);
}

}  // namespace engine
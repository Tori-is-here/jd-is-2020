#ifndef ENGINE_ACTOR_H
#define ENGINE_ACTOR_H

#include "ActorBinding.h"
#include "ActorComponent.h"
#include "GameEvent.h"
#include "Pickable.h"
#include "Template.h"

namespace engine {

class ActorTemplate : public TemplatePickable {
public:
    static const u32 c_id = 0x1B857BCE;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return TemplatePickable::IsClassId(id);
    }

    ActorTemplate();
    virtual ~ActorTemplate();

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ActorTemplate>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    Vector<ActorComponentTemplate*>& GetComponents() { return m_components; }
    const Vector<ActorComponentTemplate*>& GetComponents() const { return m_components; }
    template <class T>
    T* GetComponentTemplate();
    bbool GetUnk54() const { return m_unk54; }
    bbool IsHidden() const { return m_isHidden; }
    bbool GetUnk5C() const { return m_unk5C; }

private:
    Vector<ActorComponentTemplate*> m_components;
    bbool m_unk54;
    bbool m_isHidden;
    bbool m_unk5C;
};

// An object that consists of components
class Actor : public Pickable, public EventSender {
public:
    static const u32 c_id = 0x97CA628B;

    static const char* GetTypeName() NEVER_INLINE { return GetObjectName(); }
    static const char* GetObjectName();

    // What is needed to make the actor again
    struct SavedState {
        Actor* m_actor;
        u32 m_enabled : 1;
        u32 m_unk4_1 : 1;
        u32 m_unk4_2 : 1;
        Vector<ObjectReference> m_children;
    };

    static void CreatePool();
    static void DestroyPool();
    static void* operator new(size_t size);
    static void* operator new(size_t size, MemoryId) { return operator new(size); }
    static void* operator new(size_t size, void* p);
    static Actor* New();
    static void operator delete(void* p);

    Actor();
    virtual ~Actor();

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Pickable::IsClassId(id);
    }

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<Actor>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Remove();
    virtual void GetSceneTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const;
    virtual void GetBaseTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const;
    virtual void Load(u32 mode);
    virtual void Start(bbool unk);
    virtual void Stop(bbool unk);
    virtual void Unload(bbool unk);
    virtual bbool Unk48();
    virtual void Update(f32 time);
    virtual void Draw(void* unk);
    virtual void OnEvent(GameEvent* event) { EventSender::ReceiveEvent(event); }
    virtual void Activate();
    virtual void Deactivate();
    virtual void Unk60();
    virtual void Unk64();
    virtual void Unk6C();
    virtual void Unk70();
    virtual void OnDepthChanged(f32 depth);
    virtual void OnScaleChanged(const Vec2& scale);
    virtual void Unk84();
    virtual void LoadTemplate();
    virtual bbool Unk14() { return 1; }
    virtual void OnReload();
    virtual bbool BeginSending(GameEvent* event);
    virtual bbool CanSendTo(GameEvent* event, EventListener* listener);
    virtual void EndSending(GameEvent* event);
    virtual void RestoreState(SavedState& state, u32 mode);

    void AddComponent(ActorComponent* component);
    void ClearComponents(bbool destroy, bbool unload);
    f32 GetRadius();
    Vec3 GetFoot();
    void Reload();
    // Is loaded together with the actor
    TextureReference LoadResource(u32 type, const Path& path);
    void ReleaseResource(const TextureReference& x);
    void SaveState(SavedState& state, bbool unk1, bbool unk2);
    void Unk14D61C();
    void Bind(bbool isRuntime, Actor* parent, u32 type, u32 typeValue, bbool useParentFlip, u32 scaleMode,
              bbool removeWithParent, u32 unk);
    void SetBinding(ActorBinding* binding, u32 unk);
    void BindToParent(u32 mode);
    void Unbind();
    void UnbindChildren(bbool runtimeOnly);
    void UpdateInParent();
    void UpdateChildren();
    Vec3 GetInitialScenePosition(bbool inScene) const;
    void SetPosition(const Vec3& x, bbool unk);
    void MoveTo(const Vec3& x);
    f32 GetInitialSceneAngle(bbool inScene) const;
    Vec3 GetInitialLocalPosition() const;
    Vec3 GetLocalPosition() const;
    void SetLocalPosition(const Vec3& x);
    void SetLocalPosition(const Vec2& x);
    f32 GetInitialLocalAngle() const;
    void SetLocalAngle(f32 x);
    Vec2 GetInitialLocalScale() const;
    Vec2 GetLocalScale() const;
    void SetLocalScale(const Vec2& x);

    template <class T>
    T* GetComponent();
    template <class T>
    bbool HasComponent();

    ActorBinding* GetBinding() const { return m_binding; }
    ActorChildren& GetChildren() { return m_children; }
    ObjectReference GetParentReference() const { return m_binding ? m_binding->GetParent() : ObjectReference(); }
    Actor* GetParent() const
    {
        Actor* parent = static_cast<Actor*>(GetParentReference().Get());
        if (parent)
            return parent;
        return NULL;
    }

protected:
    class Pool;

    void UpdateTemplatePath();
    void ResetComponents()
    {
        u32 count = m_components.size();
        for (u32 i = 0; i < count; ++i)
            m_components[i]->OnReset();
    }
    void UnbindRuntime();
    void CreateComponents();
    void CreateComponents(const ActorTemplate* actorTemplate);
    void InitComponents(u32 mode);
    void LoadComponents(u32 mode);

    static Pool* s_pool;

    Vector<ActorComponent*> m_components;
    u32 m_unkC4_0 : 1;
    u32 m_linkCapturesEvents : 1;
    u32 m_componentsActive : 1;
    u32 m_componentsLoaded : 1;
    u32 m_componentsStarted : 1;
    u32 m_sentToLink : 1;
    u32 m_noTemplate : 1;
    ActorChildren m_children;
    ActorBinding* m_binding;
    LinkComponent* m_link;
};

template <class T>
T* ActorTemplate::GetComponentTemplate()
{
    for (u32 i = 0; i < m_components.size(); ++i)
    {
        ActorComponentTemplate* component = m_components[i];
        if (component)
        {
            if (component->IsClass(T::c_id))
                return static_cast<T*>(component);
        }
    }
    return NULL;
}

template <class T>
T* Actor::GetComponent()
{
    for (u32 i = 0; i < m_components.size(); ++i)
    {
        ActorComponent* component = m_components[i];
        if (component)
        {
            if (component->IsClass(T::c_id))
                return static_cast<T*>(component);
        }
    }
    return NULL;
}

template <class T>
bbool Actor::HasComponent()
{
    return GetComponent<T>() != NULL;
}

}  // namespace engine

#endif  // ENGINE_ACTOR_H
#ifndef ENGINE_ACTOR_COMPONENT_H
#define ENGINE_ACTOR_COMPONENT_H

#include "GameEvent.h"
#include "Template.h"

namespace engine {

class Actor;
class ActorComponent;
class ActorTemplate;

// What the components of a kind have in common
class ActorComponentTemplate : public FactoryObject {
public:
    static const u32 c_id = 0x8DA3A87A;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName();

    virtual ~ActorComponentTemplate() {}

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags) {}
    virtual void SetInBlock() { m_inBlock = 1; }
    virtual ActorComponent* CreateComponent() const = 0;
    virtual u32 GetComponentId() const = 0;
    virtual bbool Load(bbool unk) { return 1; }
    virtual void Unload(bbool unk) {}

    void SetActorTemplate(ActorTemplate* x) { m_actorTemplate = x; }

protected:
    bbool m_inBlock;
    u32 m_unk8;
    ActorTemplate* m_actorTemplate;
};

// Something that an actor can do
class ActorComponent : public FactoryObject, public EventListener {
public:
    static const u32 c_id = 0x9F18A5D3;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName();

    virtual ~ActorComponent() {}

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void OnEvent(GameEvent* event) {}
    virtual bbool NeedsUpdate() const = 0;
    virtual bbool NeedsDraw() const = 0;
    virtual bbool Unk3C() { return 0; }
    virtual void Update(f32 time) {}
    virtual void Draw(void* unk) {}
    virtual void OnReset() {}
    virtual void Activate() {}
    virtual void Deactivate() {}
    virtual void Load(u32 mode) {}
    virtual void Start() {}
    virtual void Stop() {}
    virtual void OnReload() {}
    virtual void Unk64() {}
    virtual void Unk68() {}
    virtual void OnDepthChanged(f32 depth, f32 position) {}
    virtual void OnScaleChanged(const Vec2& scale, const Vec2& old) {}
    virtual void Unk74() {}
    virtual void Unload() {}
    virtual bbool Unk7C() { return 1; }
    virtual void Unk80() {}
    virtual String8 GetListenerName();
    virtual void Unk88() {}
    virtual void Unk8C() {}
    virtual void Unk90() {}
    virtual void Unk94() {}

    void SetActor(Actor* x) { m_actor = x; }
    void SetTemplate(const ActorComponentTemplate* x);

protected:
    Actor* m_actor;
    const ActorComponentTemplate* m_template;
};

class LinkComponentTemplate : public ActorComponentTemplate {
public:
    bbool CapturesEvents() const { return m_capturesEvents; }

private:
    bbool m_capturesEvents;
};

// Passes events on to other actors
class LinkComponent : public ActorComponent {
public:
    static const u32 c_id = 0x44376F1B;

    const LinkComponentTemplate* GetTemplate() const { return static_cast<const LinkComponentTemplate*>(m_template); }
    void Send(GameEvent* event, bbool unk);
};

class PhysComponent : public ActorComponent {
public:
    static const u32 c_id = 0x4CABF630;

    f32 GetRadius() const;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_COMPONENT_H
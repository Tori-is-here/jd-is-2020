#ifndef ENGINE_ACTOR_COMPONENT_H
#define ENGINE_ACTOR_COMPONENT_H

#include "Color.h"
#include "GameEvent.h"
#include "ObjectPath.h"
#include "StringId.h"
#include "Template.h"

namespace engine {

class Actor;
class ActorComponent;
class ActorComponentTemplate;
class ActorTemplate;

// Something that an actor can do
class ActorComponent : public FactoryObject, public EventListener {
public:
    static const u32 c_id = 0x9F18A5D3;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName();

    ActorComponent();
    virtual ~ActorComponent();

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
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
    virtual void ReceiveEvent(GameEvent* event) {}
    virtual String8 GetListenerName();
    virtual void Unk88() {}
    virtual void Unk8C() {}
    virtual void Unk90() {}
    virtual void Unk94(bbool& x) { x = 1; }

    void SetActor(Actor* x) { m_actor = x; }
    void SetTemplate(const ActorComponentTemplate* x);

protected:
    Actor* m_actor;
    const ActorComponentTemplate* m_template;
};

// What the components of a kind have in common
class ActorComponentTemplate : public TemplateObject {
public:
    static const u32 c_id = 0x8DA3A87A;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return TemplateObject::IsClassId(id);
    }

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName();

    ActorComponentTemplate() : m_actorTemplate(NULL) {}
    virtual ~ActorComponentTemplate() {}

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual ActorComponent* CreateComponent() const = 0;
    virtual u32 GetComponentId() const = 0;
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    void SetActorTemplate(ActorTemplate* x) { m_actorTemplate = x; }

protected:
    ActorTemplate* m_actorTemplate;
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

    // An actor that gets the events
    struct Child {
        ObjectPath m_path;
        u32 m_unk20[4];
    };

    Vector<Child>& GetChildren() { return m_children; }

private:
    Vector<Child> m_children;
};

// A bone of an animation, at the current time
struct Bone {
    Vec2 m_position;
    u8 m_unk8[0x18];
    Vec2 m_xAxis;
    u8 m_unk28[0xC];
    f32 m_alpha;
};

// Shows an animation
class AnimComponent : public ActorComponent {
public:
    static const u32 c_id = 0xA6E4EFBA;

    bbool IsReady() const;
    // Its place, or -1
    u32 FindBone(const StringId& name) const;
    Bone* GetBone(u32 i);

    bbool IsPlaying() const { return m_playing.size() != 0; }
    f32 GetAlpha() const { return m_alpha; }
    const Color& GetColor() const { return m_color; }
    void SetHasBoundActors()
    {
        m_unk244_12 = 1;
        m_unk244_11 = 1;
    }

private:
    u8 m_unk10[8];
    f32 m_alpha;
    u8 m_unk1C[0x64];
    Vector<u32> m_playing;
    u8 m_unk8C[0x184];
    Color m_color;
    u8 m_unk220[0x24];
    u32 m_unk244_0 : 11;
    u32 m_unk244_11 : 1;
    u32 m_unk244_12 : 1;
    u32 m_unk244_13 : 19;
};

// Shows a picture
class GraphicComponent : public ActorComponent {
public:
    static const u32 c_id = 0x804757FE;

    f32 GetAlpha() const { return m_alpha * m_color.GetAlpha(); }
    const Color& GetColor() const { return m_color; }
    bbool HasMoved() const { return m_moved; }
    void ClearMoved() { m_moved = 0; }

private:
    u8 m_unk10[8];
    f32 m_alpha;
    u8 m_unk1C[0x10];
    u32 m_unk2C_0 : 5;
    u32 m_moved : 1;
    u32 m_unk2C_6 : 26;
    u8 m_unk30[0xC];
    Color m_color;
};

class PhysComponent : public ActorComponent {
public:
    static const u32 c_id = 0x4CABF630;

    f32 GetRadius() const;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_COMPONENT_H
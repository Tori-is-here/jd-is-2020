#ifndef ENGINE_LINK_COMPONENT_H
#define ENGINE_LINK_COMPONENT_H

#include "ActorComponent.h"
#include "ObjectPath.h"
#include "StringId.h"

namespace engine {

class LinkComponent_Template;

// Passes events on to other actors
class LinkComponent : public ActorComponent {
public:
    static const u32 c_id = 0x44376F1B;

    // Something about a link that other components look for
    struct Attribute {
        Attribute() {}
        Attribute(const Attribute& x) : m_id(x.m_id), m_value(x.m_value) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags);

        struct HasId {
            HasId(const StringId& id) : m_id(id) {}
            bbool operator()(const Attribute& x) const { return m_id == x.m_id; }

            StringId m_id;
        };

        StringId m_id;
        String8 m_value;
    };

    // An actor that gets the events
    class Child {
    public:
        Child() : m_unk2C(0) {}
        ~Child();

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);

        // These don't change the value if the link doesn't have the attribute
        bbool GetAttribute(const StringId& id, f32& value) const;
        bbool GetAttribute(const StringId& id, u32& value) const;

        const ObjectPath& GetPath() const { return m_path; }
        bbool HasAttributes() const { return m_attributes.size() != 0; }

    private:
        void SerializeMembers(Serializer& serializer, u32 flags);

        ObjectPath m_path;
        Vector<Attribute> m_attributes;
        u32 m_unk2C;
    };

    // Finds the actors one by one
    class Iterator {
    public:
        Iterator(LinkComponent* links, bbool unk);
        Actor* GetNext();

    private:
        LinkComponent* m_links;
        u32 m_count;
        u32 m_index;
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    LinkComponent();
    virtual ~LinkComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 0; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Activate();
    virtual void Deactivate();

    static LinkComponent* New() NEVER_INLINE;

    // Can leave out the children with attributes
    void Send(GameEvent* event, bbool onlyPlain);

    const LinkComponent_Template* GetTemplate() const;
    Vector<Child>& GetChildren() { return m_children; }

private:
    void AddLinks();
    void RemoveLinks();

    Vector<Child> m_children;
};

class LinkComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x642599B5;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    LinkComponent_Template();
    virtual ~LinkComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) LinkComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) LinkComponent; }
    virtual u32 GetComponentId() const { return LinkComponent::c_id; }

    bbool CapturesEvents() const { return m_capturesEvents; }

private:
    bbool m_capturesEvents;
};

inline LinkComponent* LinkComponent::New() { return new (MemoryId_Serializer) LinkComponent; }

inline const LinkComponent_Template* LinkComponent::GetTemplate() const
{
    return static_cast<const LinkComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_LINK_COMPONENT_H

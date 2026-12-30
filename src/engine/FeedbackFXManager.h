#ifndef ENGINE_FEEDBACK_FX_MANAGER_H
#define ENGINE_FEEDBACK_FX_MANAGER_H

#include "FxDescriptor.h"
#include "Map.h"
#include "Template.h"

namespace engine {

class Actor;

// What is heard and seen when something happens to an actor
class Feedback {
public:
    enum Flag { Flag_Sounds = 1, Flag_Effects = 4, Flag_Unk8 = 8, Flag_Unk10 = 0x10 };

    Feedback()
        : m_actorName(StringId::c_invalid), m_unk8(0), m_unkC(0), m_unk10(1), m_flags(0), m_unk18(1), m_unk1C(0),
          m_unk20(1), m_unk28(-1), m_unk2C(0), m_unk48(0), m_unk4C(StringId::c_invalid), m_unk50(StringId::c_invalid)
    {
    }

    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
    // Finds out what it has
    void UpdateFlags();

    const StringId& GetActorName() const { return m_actorName; }
    const Vector<StringId>& GetEffects() const { return m_effects; }

private:
    StringId m_actorName;
    StringId m_unk4;
    s32 m_unk8;
    s32 m_unkC;
    s32 m_unk10;
    u32 m_flags;
    s32 m_unk18;
    s32 m_unk1C;
    s32 m_unk20;
    StringId m_unk24;
    s32 m_unk28;
    u32 m_unk2C;
    Vector<StringId> m_sounds;
    Vector<StringId> m_effects;
    u32 m_unk48;
    StringId m_unk4C;
    StringId m_unk50;
};

// By what happened
class Feedbacks : public Map<StringId, Feedback> {
public:
    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
};

// By the material
class MaterialFeedbacks : public Map<StringId, Feedbacks> {
public:
    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);
};

typedef Map<StringId, MaterialFeedbacks> ActorFeedbacks;

// The name of the class is known from its id. Most other names are guesses
class FeedbackFXManager_Template : public SharedTemplate {
public:
    static const u32 c_id = 0x0918E8D3;

    // Another name for something
    struct Alias {
        static const char* GetTypeName();

        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        StringId m_name;
        StringId m_other;
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    FeedbackFXManager_Template() {}
    virtual ~FeedbackFXManager_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void* Create() const { return NewObject<FeedbackFXManager_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<Alias> m_aliases;
    ActorFeedbacks m_feedbacks;
    Vector<FxDescriptor> m_descriptors;
};

// Names are lists, from the actor's own to the default, which is last
class FeedbackFXManager {
public:
    FeedbackFXManager();
    ~FeedbackFXManager();

    void Init();

    // The materials of all effects of actors. They are loaded until they are
    // released
    void LoadMaterials(const Vector<StringId>& actors, Vector<SerializedMaterial*>& materials);
    void ReleaseMaterials(const Vector<StringId>& actors);

    Feedback* Find(const Vector<StringId>& actors, const StringId& action, const Vector<StringId>& materials);

    FxDescriptorReference* GetDescriptor(Actor* actor, FxDescriptor* descriptor);
    void ReleaseDescriptor(Actor* actor, FxDescriptorReference* descriptor);

    void FindDescriptors(const Vector<StringId>& actors, Vector<FxDescriptor*>& descriptors);
    void ReleaseDescriptors(const Vector<StringId>& actors);

    const StringId& FindAlias(const Vector<StringId>& names);
    FxDescriptor* FindDescriptor(const StringId& name);

private:
    struct Use {
        Use() : m_users(0), m_index(0) {}

        u32 m_users;
        u32 m_index;
    };

    // A descriptor that an actor uses
    struct Slot {
        Slot() : m_isFree(1), m_actor(NULL) {}

        bbool m_isFree;
        Actor* m_actor;
        FxDescriptorReference m_descriptor;
    };

    enum { c_slots = 128 };

    bbool Contains(const StringId& actor, const StringId& action, const StringId& material) NEVER_INLINE;
    Feedback* Find(const StringId& actor, const StringId& action, const StringId& material);
    void Release(u32 slot);
    void Refresh();
    void AddFeedbacks();
    void Add(Feedback* feedback);
    void LoadMaterials(Feedback* feedback, Vector<SerializedMaterial*>& materials);
    void ReleaseMaterials(Feedback* feedback);
    const StringId& GetAlias(const StringId& name);
    FxDescriptor* AddUser(const StringId& name);
    void RemoveUser(const StringId& name);

    Map<u32, s32> m_unk0;
    Map<StringId, Use> m_uses;
    ActorFeedbacks m_feedbacks;
    Map<StringId, Vector<Feedback*> > m_actorFeedbacks;
    Map<StringId, Vector<StringId> > m_actorActions;
    Map<StringId, Vector<StringId> > m_materialActions;
    Vector<Slot> m_slots;
    StringId m_defaultMaterial;
    StringId m_defaultActor;
    Map<StringId, StringId> m_aliases;
    FeedbackFXManager_Template* m_template;
};

}  // namespace engine

#endif  // ENGINE_FEEDBACK_FX_MANAGER_H
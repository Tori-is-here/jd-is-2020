#ifndef ENGINE_TAPE_CASE_COMPONENT_H
#define ENGINE_TAPE_CASE_COMPONENT_H

#include "ActorComponent.h"
#include "LowerBound.h"
#include "CompactVector.h"
#include "Map.h"
#include "Serializer.h"
#include "Tape.h"

namespace engine {

class TapeCase_Template;

// A tape that an actor has
struct TapeCaseEntry {
    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    void SerializeMembers(Serializer& serializer, u32 flags)
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Data))
        {
            serializer.SerializeId(NULL, m_label);
            serializer.SerializePath(NULL, m_path);
        }
        serializer.EndCondition();
    }

    StringId m_label;
    Path m_path;
    u32 m_group;  // only one of the group is played at a time
};

// Has tapes that can be played by their names. The name of the class is known
class TapeCase_Component : public ActorComponent, public TapePlayerListener {
public:
    static const u32 c_id = 0x231F27DE;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    TapeCase_Component() : m_ownsProvider(0), m_time(0.0), m_position(0.0f) {}
    virtual ~TapeCase_Component() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TapeCase_Component>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 0; }
    virtual void Load(u32 mode);
    virtual void Start();
    virtual void Stop();
    virtual void Unk64();
    virtual void Unk68();
    virtual void Unload();
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) TapeCase_Component; }
    virtual u32 GetComponentId() const { return c_id; }

    virtual void OnState(TapePlayer* player);

    // The provider finds the actors for clips with the id
    void SetProvider(u32 id, ActorProvider* provider);
    void GetEntries(Vector<TapeCaseEntry*>& entries) const;
    Tape* GetTape(const StringId& label) const;
    TapePlayer* GetPlayer(const StringId& label) const;
    TapePlayer* GetPlayer(const Tape* tape);
    bbool Play(const StringId& label, u32 set);
    bbool Play(const StringId& label);
    void StopAll();
    void Stop(const StringId& label);
    bbool IsReady(const StringId& label);
    bbool IsPlaying(const StringId& label);
    bbool IsPlaying();
    void AddListener(TapePlayerListener* listener);
    void RemoveListener(TapePlayerListener* listener);
    void Update(f64 time);
    // The part of a tape, from 0 to 1. Only for those that don't follow a time
    void SetPosition(f32 position);
    void SetPosition(const StringId& label, f32 position);
    void SetPosition(const char* name, f32 position);
    void SetPosition(const char* name, f32 position, s32 owner);
    void ClearActors(const StringId& label);

private:
    // The players are sorted by their labels
    struct Entry {
        Entry(const StringId& label, TapePlayer* player) : m_label(label), m_player(player) {}
        bbool operator<(const Entry& x) const { return m_label < x.m_label; }

        Tape* GetTape() const { return m_player->GetTape(); }

        StringId m_label;
        TapePlayer* m_player;
    };
    typedef Vector<Entry> Entries;
    // Where the player of a label is, or has to be
    struct FoundEntry {
        FoundEntry(const Entries::Iterator& entry, const bool& isFound) : m_entry(entry), m_isFound(isFound) {}

        Entries::Iterator m_entry;
        bool m_isFound;
    };

    struct Flag {
        Flag() {}
        Flag(bbool x) : m_x(x) {}
        operator bbool() const { return m_x; }
        bbool m_x;
    };
    struct Change {
        Change() {}
        Change(const Flag& isStopped, TapePlayer* player) : m_isStopped(isStopped), m_player(player) {}
        Flag m_isStopped;
        TapePlayer* m_player;
    };
    struct Position {
        Position(f32 value, s32 owner) : m_value(value), m_owner(owner) {}

        f32 m_value;
        s32 m_owner;
    };

    const TapeCase_Template* GetTemplate() const;
    FoundEntry Find(const StringId& label);
    FoundEntry Find(const StringId& label) const;
    static Entries::Iterator FindPlayer(Entries::Iterator first, Entries::Iterator last, TapePlayer* player);
    // Makes the player of a tape
    bbool AddTape(TapeCaseEntry& entry);
    bbool Prepare(const StringId& label);
    String8 GetFileName(const String8& path) const;
    // Stops the tapes that are in the group of a label
    void StopGroup(const StringId& label, bbool includesLabel);

    Entries m_players;
    Entries m_active;
    ActorProviders m_providers;
    bbool m_ownsProvider;  // the one without an id
    CompactVector<Change> m_changes;
    f64 m_time;
    f32 m_position;                    // of all others
    Map<String8, Position> m_positions;  // by the names of the files
    ObjectReference m_scene;
};

// The name of the class is known
class TapeCase_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x8229ABC3;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    TapeCase_Template() : m_isChanged(0) {}
    virtual ~TapeCase_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TapeCase_Template>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) TapeCase_Component; }
    virtual u32 GetComponentId() const { return TapeCase_Component::c_id; }

    void GetEntries(Vector<TapeCaseEntry*>& entries) const;
    void Add(const StringId& label, const Path& path, u32 group);
    bbool Contains(const StringId& label) const;

private:
    // Tapes of which only one is played at a time
    class Group {
    public:
        static const char* GetTypeName() NEVER_INLINE { return TapeCaseEntry::GetTypeName(); }

        void Serialize(Serializer& serializer, u32 flags)
        {
            serializer.BeginClass(sizeof(*this), 4);
            if (serializer.BeginItem(NULL, 0))
            {
                SerializeMembers(serializer, flags);
                serializer.EndObject();
            }
        }
        void SerializeMembers(Serializer& serializer, u32 flags) NEVER_INLINE
        {
            if (serializer.BeginCondition(flags, Serializer::Condition_Data))
                SerializeVector(serializer, m_entries, flags);
            serializer.EndCondition();
        }

        Vector<TapeCaseEntry> m_entries;
    };

    // Makes a group of every tape of an older version
    void Convert();
    // Removes the tapes without clips
    void RemoveEmpty();
    // Tells the tapes in which group they are
    void SetGroups();

    Map<StringId, Path> m_paths;  // only in older versions
    bbool m_isChanged;
    Vector<Group> m_groups;
};

}  // namespace engine

#endif  // ENGINE_TAPE_CASE_COMPONENT_H

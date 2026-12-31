#ifndef ENGINE_TAPE_H
#define ENGINE_TAPE_H

#include "BaseObject.h"
#include "Beat.h"
#include "Clip.h"
#include "Map.h"
#include "ObjectPath.h"
#include "ObjectReference.h"
#include "Path.h"
#include "String8.h"
#include "StringId.h"
#include "Template.h"
#include "Vector.h"

namespace engine {

// A tape is a list of clips that move, show or play something at a beat. Except
// for the word TapePlayer the names in this file are guesses

class Scene;
class TapePlayable;
class TapeCase_Component;
class TapePlayer;

f64 GetTicks(f64 beats);
// The same for a time that has half as many steps
f64 GetTicksOfHalf(f64 x);
f64 GetHalfOfTicks(f64 ticks);

// A row of clips. The name is known
class TapeTrack : public FactoryObject {
public:
    static const u32 c_id = 0x052F49F8;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    TapeTrack() : m_id(0) {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual u32 GetTrackClassId() const { return GetClassId(); }

    void SerializeMembers(Serializer& serializer, u32 flags);

private:
    u32 m_id;
    String8 m_name;
};

class TapeUnk6671DFCF : public FactoryObject {
public:
    static const u32 c_id = 0x6671DFCF;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    TapeUnk6671DFCF() : m_unk4(0) {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;

    __declspec(weak) void SerializeMembers(Serializer& serializer, u32 flags);

private:
    u32 m_unk4;
};

// The file with the clips
class Tape : public SharedTemplate {
public:
    static const u32 c_id = 0x9E845460;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return SharedTemplate::IsClassId(id);
    }

    // What its time follows
    enum Type {
        Type_Unk0 = 0,
        Type_Unk1 = 1,
        Type_Unk2 = 2,
        Type_Unk3 = 3,
        Type_Unk4 = 4,
        Type_Unk5 = 5,
        Type_Unk6 = 6
    };

    Tape();
    virtual ~Tape();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    __declspec(weak) virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);

    Vector<Clip*>& GetClips();
    void AddClip(Clip* clip);
    // Adds the clips of a class
    void FindClips(u32 id, Vector<Clip*>& clips);
    // The same for those that are between two times
    void FindClips(f64 from, f64 to, u32 id, Vector<Clip*>& clips);
    // Creates a player for the clips of one class, or all if it is invalid, that
    // are between two times
    TapePlayer* CreatePlayer(const ActorProviders& providers, u32 id, s32 start, s32 end);
    void DestroyPlayer(TapePlayer* player);
    // When the first clip has to be started, 0 if none is before the start
    s32 GetFirstStart() const;
    // The length in seconds
    f64 GetDuration() const;
    void* CreateUnk6671DFCF(u32 id);

    const String8& GetName() const { return m_name; }
    const String8& GetPathText() const { return m_pathText; }
    u32 GetBarCount() const { return m_barCount; }
    __declspec(weak) s32 GetLength() const;
    const ObjectPath& GetActorPath(u32 i) const { return m_actorPaths[i]; }
    Type GetType() const { return m_type; }
    bbool IsFreedAfterPlay() const { return m_isFreedAfterPlay; }

private:
    static Tape* New();
    void OnEdited();
    s32 GetLastEnd() const;
    void UpdateLength();

    s32 m_length;
    String8 m_name;
    String8 m_pathText;
    Vector<Clip*> m_clips;
    Vector<TapeTrack*> m_tracks;
    Vector<TapeUnk6671DFCF*> m_unk64;
    Vector<ObjectPath> m_actorPaths;
    Type m_type;
    u32 m_barCount;
    bbool m_isFreedAfterPlay;
};

// The names are left out of this version
inline const char* TapeTrack::GetName() { return NULL; }
inline const char* TapeUnk6671DFCF::GetName() { return NULL; }

// Hears of changes of a tape player
class TapePlayerListener {
public:
    virtual ~TapePlayerListener() {}

    virtual void OnStop(TapePlayer* player) {}
    virtual void OnState(TapePlayer* player) {}
    virtual void OnClipStart(TapePlayer* player, Clip* clip, Actor* actor) {}
    virtual void OnClipStop(TapePlayer* player, Clip* clip, Actor* actor) {}
};

// A clip that is found between two times
struct TimedClip {
    TimedClip()
    {
        m_player = NULL;
        m_offset = 0;
        m_start = 0;
        m_end = 0;
        m_length = 0;
        m_isReversed = 0;
    }

    void Update(f64 ticks);
    s32 GetTime(Clip* clip) const
    {
        return m_offset + (m_isReversed ? m_length - clip->GetStart() : m_end);
    }

    ClipPlayer* m_player;
    s32 m_offset;
    s32 m_length;  // of the tape that has the clip
    s32 m_start;
    s32 m_end;
    bbool m_isReversed;
};

class TapePlayer {
public:
    enum State {
        State_Stopped,
        State_Starting,
        State_Playing,
        State_Paused,
        State_Pausing,
        State_Resuming
    };

    TapePlayer(Tape* tape);
    ~TapePlayer();

    void Start(bbool unk);
    void Stop();
    void Update(f64 ticks);
    void SetTime(f64 ticks);
    // Starts at the time
    void StartAt(f64 ticks);
    void Resume();
    void Pause(f64 ticks);
    f64 GetTime() const;
    // These take times in ticks
    bbool IsReady(f64 start, f64 length);
    bbool IsClosed(f64 start, f64 length);
    bbool IsReset(f64 start, f64 length);
    void Prepare(TapeBeat tapeStart, TapeBeat start);
    void Open(f64 start, f64 length, u32 set);
    void Close(f64 start, f64 length);
    void Reset(f64 start, f64 length);
    void SetUnk30(Scene* scene);
    void SetResources(Pickable::ResourceSet* x);
    void SetActor(const ObjectReference& actor);
    ObjectReference GetScene() const;
    bbool IsPlaying() const;
    bbool IsStopped() const { return m_state == 0; }
    u32 GetClipCount() const;
    ClipPlayer* GetClip(u32 i) const;
    void AddClip(ClipPlayer* clip);
    // Adds the clips of a class
    void FindClips(u32 id, Vector<ClipPlayer*>& clips) const;
    void SetName(const String8& name);
    void SetParent(ClipPlayer* parent);
    TapePlayer* GetParent() const;
    ClipPlayer* GetParentClip() const { return m_parent; }
    ActorProvider* GetProvider(const u32& id);
    void SetProviders(const ActorProviders& providers);
    void SetProvider(u32 id, ActorProvider* provider);
    void Load();
    void Prepare();
    void Release();
    void Unload();
    // Makes the clips again after the tape has changed
    void Reload(const ActorProviders& providers);
    void Refresh();
    void ClearActors();
    void OnSeek();
    void Notify(bbool isStart, Clip* clip, Actor* actor);
    // Adds the clips between two times
    void GetClips(Vector<TimedClip>& clips, s32 from, s32 to, s32 offset, s32 length, bbool isReversed);
    bbool IsWaiting() const;
    void SetTape();
    void SetStart(const TapeBeat& tapeStart, const TapeBeat& start);

    Tape* GetTape() const { return m_tape; }
    const String8& GetName() const { return m_name; }
    void SetReversed(bbool isReversed) { m_isReversed = isReversed; }
    Pickable::ResourceSet* GetResources() const { return m_resources; }
    const ObjectReference& GetActor() const { return m_actor; }
    const ActorProviders& GetProviders() const { return m_providers; }
    void AddListener(TapePlayerListener* listener)
    {
        if (m_listeners.FindIndex(listener) == -1)
            m_listeners.push_back(listener);
    }
    void RemoveListener(TapePlayerListener* listener)
    {
        s32 i = m_listeners.FindIndex(listener);
        if (i != -1)
            m_listeners.RemoveFast(i);
    }
    void SetLabel(const StringId& label);
    void ResetStartTime() { m_startTime = 0.0; }

private:
    void ChangeState(State state);
    void SetState(State state);
    s32 CreateClips();
    s32 DestroyClips();
    bbool PlayClip(ClipPlayer* clip, f64 ticks);
    bbool PlaySkippedClip(ClipPlayer* clip, f64 previous, f64 ticks);
    bbool StopClip(ClipPlayer* clip, f64 ticks, bbool isUpdated);
    bbool IsInClip(f64 ticks, Clip* clip) const;
    void Seek(f64 ticks, s32 from, u32 flags);
    void SortClips();
    // Adds the players of the tapes in the tape
    void GetPlayers(Vector<TapePlayer*>& players) const;
    bbool IsStoppedAtEnd() const;

    bbool m_hasClips;
    State m_state;
    u32 m_isReversed : 1;
    u32 m_unk8 : 31;
    f64 m_startTime;
    f64 m_time;
    Tape* m_tape;
    Vector<ClipPlayer*> m_clips;
    Scene* m_scene;
    Pickable::ResourceSet* m_resources;
    ObjectReference m_actor;
    String8 m_name;
    u32 m_unk48;
    ClipPlayer* m_parent;
    ActorProviders m_providers;
    TapeBeat m_tapeStart;
    TapeBeat m_start;
    Vector<TapePlayerListener*> m_listeners;
    u32 m_set;
};

// Does the same with all players
class TapePlayerList {
public:
    TapePlayerList();
    ~TapePlayerList();

    void Start(bbool unk);
    void Stop();
    void Update(f64 ticks);
    void Add(TapePlayer* player);
    void Remove(TapePlayer* player);
    void SetTime(s32 ticks);
    // These return 1 if it is true for all players
    bbool IsReady(TapeBeat start, TapeBeat length);
    bbool IsClosed(TapeBeat start, TapeBeat length);
    bbool IsReset(TapeBeat start, TapeBeat length);
    void Prepare(const TapeBeat& tapeStart, const TapeBeat& start);
    void Close(TapeBeat start, TapeBeat length);
    void Reset(TapeBeat start, TapeBeat length);
    void Open(TapeBeat start, TapeBeat length, u32 set);
    void Clear();

    void GetPlayers(Vector<TapePlayer*>& players) const { players = m_players; }

private:
    Vector<TapePlayer*> m_players;
};

// Hears of the players that are added to a scene
class TapeListener : public BaseObject {
public:
    virtual void OnTapeAdded(TapePlayer* player) = 0;
    virtual void OnTapeRemoved(TapePlayer* player) = 0;
};

// The tape players of the scenes
class TapeRegistry {
public:
    enum Kind {
        Kind_Unk0,
        Kind_Unk1,
        Kind_Unlisted
    };

    TapeRegistry();

    static TapeRegistry& Get()
    {
        static TapeRegistry s_registry;
        return s_registry;
    }

    void Update(f64 time);
    void AddPlayer(s32 kind, ObjectReference scene, TapePlayer* player, const StringId& label);
    void RemovePlayer(s32 kind, ObjectReference scene, TapePlayer* player);
    void AddListener(ObjectReference scene, BaseObject* listener);
    void RemoveListener(ObjectReference scene, BaseObject* listener);
    // Finds the players of a scene that have the label
    void GetPlayers(ObjectReference scene, Vector<TapePlayer*>& players, const StringId& label);
    // Those that are updated
    void AddCase(TapeCase_Component* x) { m_cases.push_back(x); }
    s32 FindCase(TapeCase_Component* x) const { return m_cases.FindIndex(x); }
    Vector<TapeCase_Component*>& GetCases() { return m_cases; }

private:
    struct Entry {
        Entry(const StringId& label, TapePlayer* player) : m_label(label), m_player(player) {}

        StringId m_label;
        TapePlayer* m_player;
    };

    Vector<TapeCase_Component*> m_cases;
    Map<ObjectReference, Vector<Entry> > m_players;
    Map<ObjectReference, Vector<ObjectReference> > m_listeners;
    u32 m_unk3C;
};

// All objects of the classes TapePlayer and TapePlayable
class TapeObjects {
public:
    TapeObjects();
    ~TapeObjects();

    static TapeObjects& Get()
    {
        static TapeObjects s_objects;
        return s_objects;
    }

    void Add(TapePlayer* player);
    void Remove(TapePlayer* player);
    // Adds the players of the tapes with the name
    void Find(const String8& name, Vector<TapePlayer*>& players) const;
    void Add(TapePlayable* playable) { m_playables.push_back(playable); }
    void Remove(TapePlayable* playable);

private:
    Vector<TapePlayer*> m_players;
    Vector<TapePlayable*> m_playables;
    Mutex m_mutex;
};

// Plays a tape at the current time of a set of music. Returns whether it is
// possible
bbool PlayTape(TapePlayer* player, u32 set);
bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start);
bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start, TapeBeat length);

}  // namespace engine

#endif  // ENGINE_TAPE_H

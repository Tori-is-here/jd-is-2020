#ifndef ENGINE_TAPE_H
#define ENGINE_TAPE_H

#include "BaseObject.h"
#include "Beat.h"
#include "Map.h"
#include "ObjectReference.h"
#include "Path.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

// A tape is a list of clips that move, show or play something at a beat. Except
// for the word TapePlayer the names in this file are guesses

class Scene;
class TapePlayable;
class TapeUpdater;
class TapePlayer;

// The time of a tape has 24 steps for each beat
const f32 c_ticksPerBeat = 24.0f;

f64 GetTicks(f64 beats);
// The same for a time that has half as many steps
f64 GetTicksOfHalf(f64 x);
f64 GetHalfOfTicks(f64 ticks);

// The file with the clips
class Tape {
public:
    enum Type {
        Type_Unk0 = 0,
        Type_Unk1 = 1
    };

    // Creates a player for the clips of one kind, or all if it is invalid, that
    // are between two times
    TapePlayer* CreatePlayer(const ObjectReference& unk, u32 kind, s32 start, s32 end);
    void DestroyPlayer(TapePlayer* player);

    const Path& GetPath() const { return m_path; }
    const String8& GetName() const { return m_name; }
    s32 GetLength() const;
    Type GetType() const { return m_type; }

private:
    u8 m_unk0[0x10];
    Path m_path;
    u8 m_unk28[0xC];
    String8 m_name;
    u8 m_unk40[0x3C];
    Type m_type;
};

class TapePlayer {
public:
    void Start(bbool unk);
    void Stop();
    void Update(f64 ticks);
    void SetTime(f64 ticks);
    // These take times in ticks
    bbool IsReady(f32 start, f32 length);
    bbool IsClosed(f32 start, f32 length);
    bbool IsReset(f32 start, f32 length);
    void Prepare(TapeBeat tapeStart, TapeBeat start);
    void Open(f32 start, f32 length, u32 set);
    void Close(f32 start, f32 length);
    void Reset(f32 start, f32 length);
    void SetUnk30(Scene* scene);
    void SetUnk34(void* x);
    void SetActor(const ObjectReference& actor);
    ObjectReference GetScene() const;
    bbool IsPlaying() const;
    bbool IsStopped() const { return m_state == 0; }
    u32 GetClipCount() const;
    void Unk396458();
    void Unk3964C4();
    void Unk39C2EC();
    void SetStart(const TapeBeat& tapeStart, const TapeBeat& start);

    Tape* GetTape() const { return m_tape; }
    void* GetUnk34() const { return m_unk34; }
    const ObjectReference& GetActor() const { return m_actor; }
    const ObjectReference& GetUnk50() const { return m_unk50; }

private:
    u32 m_unk0;
    s32 m_state;
    u8 m_unk8[0x18];
    Tape* m_tape;
    u8 m_unk24[0xC];
    Scene* m_scene;
    void* m_unk34;
    ObjectReference m_actor;
    u8 m_unk3C[0x14];
    ObjectReference m_unk50;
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

// The name and the purpose are guesses
class TapeUpdater {
public:
    void Update(f64 time);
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

private:
    struct Entry {
        Entry(const StringId& label, TapePlayer* player) : m_label(label), m_player(player) {}

        StringId m_label;
        TapePlayer* m_player;
    };

    Vector<TapeUpdater*> m_updaters;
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

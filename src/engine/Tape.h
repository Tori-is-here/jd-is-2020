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
class TapePlayer;

// The time of a tape has 24 steps for each beat
const f32 c_ticksPerBeat = 24.0f;

f64 GetTicks(f64 beats);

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
    s32 GetLength() const;
    Type GetType() const { return m_type; }

private:
    u8 m_unk0[0x10];
    Path m_path;
    u8 m_unk28[0x54];
    Type m_type;
};

class TapePlayer {
public:
    void SetUnk30(Scene* scene);
    void SetUnk34(void* x);
    void SetActor(const ObjectReference& actor);
    ObjectReference GetScene() const;
    bbool IsPlaying() const;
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
    u8 m_unk0[0x20];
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
    void Prepare(TapeBeat tapeStart, TapeBeat start);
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
    TapeRegistry();

    static TapeRegistry& Get()
    {
        static TapeRegistry s_registry;
        return s_registry;
    }

    void AddListener(ObjectReference scene, BaseObject* listener);
    void RemoveListener(ObjectReference scene, BaseObject* listener);
    // Finds the players of a scene that have the label
    void GetPlayers(ObjectReference scene, Vector<TapePlayer*>& players, const StringId& label);

private:
    struct Entry {
        StringId m_label;
        TapePlayer* m_player;
    };

    Vector<void*> m_unk0;
    Map<ObjectReference, Vector<Entry> > m_players;
    Map<ObjectReference, Vector<ObjectReference> > m_listeners;
    u32 m_unk3C;
};

// All objects of the class TapePlayable
class TapePlayables {
public:
    TapePlayables();
    ~TapePlayables();

    static TapePlayables& Get()
    {
        static TapePlayables s_playables;
        return s_playables;
    }

    void Add(TapePlayable* playable) { m_new.push_back(playable); }
    void Remove(TapePlayable* playable);

private:
    Vector<TapePlayable*> m_playables;
    Vector<TapePlayable*> m_new;
    Mutex m_mutex;
};

// Plays a tape at the current time of a set of music. Returns whether it is
// possible
bbool PlayTape(TapePlayer* player, u32 set);
bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start);
bbool PlayTape(TapePlayer* player, u32 set, TapeBeat start, TapeBeat length);

}  // namespace engine

#endif  // ENGINE_TAPE_H

#ifndef ENGINE_CLIP_H
#define ENGINE_CLIP_H

#include "Beat.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "ObjectReference.h"
#include "Vector.h"

namespace engine {

class ActorProvider;
class Clip;
class Scene;
class Tape;
class TapePlayer;

// Finds the actors for the clips. The name is a guess
class ActorProvider {
public:
    virtual ~ActorProvider() {}

    virtual void GetActors(void* unk, Vector<ObjectReference>& actors) = 0;
};

typedef Map<u32, ActorProvider*> ActorProviders;

// What is playing a clip. Its name is known, the others of this class are guesses
class ClipPlayer : public FactoryObject {
public:
    static const u32 c_id = 0x0D53DBA7;

    ClipPlayer();
    virtual ~ClipPlayer() {}

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    // The id of the class of its clips
    virtual u32 GetClipId() const = 0;
    virtual void Update(f64 ticks);
    virtual void Load();
    virtual void Prepare();
    virtual void Release();
    virtual void Unload();
    virtual void Start();
    virtual void Stop();
    virtual void SetScene(Scene* scene);
    virtual void SetUnk34(void* x);
    virtual void SetActor(const ObjectReference& actor);
    virtual void Open(f64 start, f64 length, u32 set);
    virtual void Prepare(TapeBeat tapeStart, TapeBeat start);
    virtual bbool IsReady(f64 start, f64 length);
    virtual bbool IsClosed(f64 start, f64 length);
    virtual bbool IsReset(f64 start, f64 length);
    virtual void Close(f64 start, f64 length);
    virtual void Reset(f64 start, f64 length);
    virtual void SetTape(Tape* tape);
    virtual void SetStart(const TapeBeat& tapeStart, const TapeBeat& start);
    virtual void OnStop();
    virtual void SetProvider(u32 id, ActorProvider* provider);
    virtual void OnSeek();
    virtual bbool IsSkipped();
    virtual void Clear();
    virtual void SetClip(Clip* clip);

    bbool IsActive() const;
    void SetActive(bbool active);
    void SetProviders(const ActorProviders& providers);
    void SetPlayer(TapePlayer* player) { m_player = player; }
    void SetParent(ClipPlayer*) {}

    Clip* GetClip() const { return m_clip; }
    TapePlayer* GetPlayer() const { return m_player; }

protected:
    Clip* m_clip;
    bbool m_isActive;
    TapePlayer* m_player;
};

// One that does something with actors
class ActorClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0x3C33C23F;

    void ClearActors() { m_actors.clear(); }

protected:
    Vector<ObjectReference> m_actors;
};

// One that comes before the others at the same time
class FirstClipPlayer : public ActorClipPlayer {
public:
    static const u32 c_id = 0xB6CE9669;
};

// Makes an actor. The name is known
class SpawnActorClipPlayer : public ActorClipPlayer {
public:
    static const u32 c_id = 0xB13D5036;

    void Refresh();
};

// Plays another tape. The name is known
class TapeReferenceClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0x7BE3F2D6;

    void SetTime(f64 ticks);
    TapePlayer* GetTapePlayer() const { return m_tapePlayer; }
    s32 GetLength() const { return m_length; }
    // Adds the clips that are between two times
    void GetClips(Vector<struct TimedClip>& clips, s32 from, s32 to, s32 offset, bbool isReversed);

private:
    Tape* m_tape;
    TapePlayer* m_tapePlayer;
    s32 m_length;
};

// Something that happens in a tape. The name is known
class Clip : public FactoryObject {
public:
    static const u32 c_id = 0x79D005EF;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    virtual bbool IsEnabled() const;
    virtual void Unk20();
    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player);
    virtual u32 GetPlayerId() const;
    virtual s32 GetLength() const;
    // Whether the tape is at least as long as this
    virtual bbool IsCounted() const;
    virtual void Unk38();
    // How much earlier than the start, as a negative number, and how much later
    // than the end it has to be played
    virtual s32 GetLead() const;
    virtual s32 GetTail() const;

    // Does nothing in this version
    void OnTape() NEVER_INLINE;
    s32 GetStart() const { return m_start; }
    s32 GetEnd() const { return GetStart() + GetLength(); }

private:
    s32 m_start;
};

// The name is left out of this version
inline const char* Clip::GetName() { return NULL; }
inline void Clip::OnTape() {}

}  // namespace engine

#endif  // ENGINE_CLIP_H

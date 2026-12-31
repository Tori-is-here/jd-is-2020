#ifndef ENGINE_CLIP_H
#define ENGINE_CLIP_H

#include "Beat.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "ObjectPath.h"
#include "ObjectReference.h"
#include "Pickable.h"
#include "Vector.h"

namespace engine {

class Actor;
class ActorProvider;
class Clip;
class Scene;
class Tape;
class TapePlayer;

// Finds the actors for the clips. The name is a guess
class ActorProvider {
public:
    virtual ~ActorProvider() {}

    virtual ObjectReference FindActor(const ObjectPath& path) = 0;
};

typedef Map<u32, ActorProvider*> ActorProviders;

// Plays a clip
class ClipPlayer : public FactoryObject {
public:
    static const u32 c_id = 0x0D53DBA7;
    static bbool IsClassId(u32 id) { return id == c_id; }

    ClipPlayer();
    ClipPlayer(Clip* clip);
    virtual ~ClipPlayer() {}

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    // The id of the class of its clips
    virtual u32 GetClipId() const = 0;
    virtual void Update(f64 ticks) = 0;
    virtual void Load() {}
    virtual void Prepare() {}
    virtual void Release() {}
    virtual void Unload() {}
    virtual void Start() {}
    virtual void Stop() {}
    virtual void SetScene(Scene* scene) {}
    virtual void SetResources(Pickable::ResourceSet* x) {}
    virtual void SetActor(const ObjectReference& actor) {}
    virtual void Open(f64 start, f64 length, u32 set) {}
    virtual void Prepare(const TapeBeat& tapeStart, const TapeBeat& start) {}
    virtual bbool IsReady(f64 start, f64 length) { return 1; }
    virtual bbool IsClosed(f64 start, f64 length) { return 1; }
    virtual bbool IsReset(f64 start, f64 length) { return IsClosed(start, length); }
    virtual void Close(f64 start, f64 length) {}
    virtual void Reset(f64 start, f64 length) { Close(start, length); }
    virtual void SetTape(Tape* tape) {}
    virtual void SetStart(const TapeBeat& tapeStart, const TapeBeat& start) {}
    virtual void OnStop() {}
    virtual void SetProvider(u32 id, ActorProvider* provider) {}
    virtual void OnSeek();
    virtual bbool IsSkipped() { return 0; }
    virtual void Clear();
    virtual void SetClip(Clip* clip) { m_clip = clip; }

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

// Plays a clip that does something with actors
class ClipPlayerWithActor : public ClipPlayer {
public:
    static const u32 c_id = 0x3C33C23F;
    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ClipPlayer::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayer::IsClass(id);
    }

    ClipPlayerWithActor() {}
    ClipPlayerWithActor(Clip* clip);
    virtual __declspec(weak) ~ClipPlayerWithActor();

    virtual void Clear();

    void ClearActors() { m_actors.clear(); }

protected:
    // Those that exist now. The vector is the same for all players
    const Vector<Actor*>& GetActors();
    const String8& GetTapeName() const;

private:
    void FindActor(u32 i);
    ActorProvider* GetProvider();

    Vector<ObjectReference> m_actors;
};

// Something that happens in a tape. The name is known
class Clip : public FactoryObject {
public:
    static const u32 c_id = 0x79D005EF;

    static const char* GetTypeName() { return GetName(); }
    static const char* GetName() NEVER_INLINE;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) Clip; }

    Clip();
    virtual __declspec(weak) ~Clip();

    virtual bbool IsEnabled() const { return 1; }
    virtual bbool Unk20() { return 0; }
    virtual ClipPlayer* CreatePlayer() { return NULL; }
    virtual void DestroyPlayer(ClipPlayer* player) {}
    virtual u32 GetPlayerId() const { return 0; }
    virtual s32 GetLength() const { return m_length; }
    // Whether the tape is at least as long as this
    virtual bbool IsCounted() const { return 1; }
    virtual u32 GetTrackClassId() const { return GetClassId(); }
    // How much earlier than the start, as a negative number, and how much later
    // than the end it has to be played
    virtual s32 GetLead() const { return 0; }
    virtual s32 GetTail() const { return 0; }

    void SerializeMembers(Serializer& serializer, u32 flags);
    Beat GetLengthInBeats() const;
    Beat GetStartBeat() const;
    // Does nothing in this version
    void OnTape() NEVER_INLINE;
    s32 GetStart() const { return m_start; }
    s32 GetEnd() const { return GetStart() + GetLength(); }

protected:
    s32 m_start;
    s32 m_length;
};

// The name is left out of this version
inline const char* Clip::GetName() { return NULL; }
inline void Clip::OnTape() {}

// One that does something with actors
class ClipWithActor : public Clip {
public:
    static const u32 c_id = 0x3C109478;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Clip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<ClipWithActor>(); }

    ClipWithActor() {}
    virtual ~ClipWithActor() {}

    void SerializeMembers(Serializer& serializer, u32 flags);

    // Indices of the actors' paths, which the tape has
    const Vector<u32>& GetActors() const { return m_actors; }

protected:
    Vector<u32> m_actors;
};

}  // namespace engine

#endif  // ENGINE_CLIP_H

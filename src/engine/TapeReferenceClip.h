#ifndef ENGINE_TAPE_REFERENCE_CLIP_H
#define ENGINE_TAPE_REFERENCE_CLIP_H

#include "Clip.h"
#include "ObjectPath.h"
#include "Path.h"

namespace engine {

// Plays another tape
class TapeReferenceClip : public Clip {
public:
    static const u32 c_id = 0x0E1E8158;

    enum Loop {
        Loop_None = 0,
        Loop_Repeat = 1,
        Loop_PingPong = 2,
        Loop_Reverse = 3,
        Loop_Unk4 = 4,
        Loop_Unk5 = 5
    };

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Clip::IsClass(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<TapeReferenceClip>(); }

    TapeReferenceClip() : m_loop(Loop_None) {}
    virtual ~TapeReferenceClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const;
    virtual s32 GetLength() const;

    void SerializeMembers(Serializer& serializer, u32 flags);

    Path& GetPath() { return m_path; }
    Loop GetLoop() const { return m_loop; }

private:
    Path m_path;
    // Actors of the other tape that are replaced
    Map<ObjectPath, ObjectPath> m_actors;
    Loop m_loop;
};

class TapeReferenceClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0x7BE3F2D6;

    TapeReferenceClipPlayer() : m_tape(NULL), m_tapePlayer(NULL), m_length(0), m_scene(NULL), m_resources(NULL), m_unk28(0) {}
    TapeReferenceClipPlayer(Clip* clip) : ClipPlayer(clip), m_tape(NULL), m_tapePlayer(NULL), m_length(0), m_scene(NULL), m_resources(NULL), m_unk28(0) {}
    virtual ~TapeReferenceClipPlayer() {}

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void* Create() const;
    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void Load();
    virtual void Prepare();
    virtual void Release();
    virtual void Unload();
    virtual void Start();
    virtual void Stop();
    virtual void SetScene(Scene* scene) { m_scene = scene; }
    virtual void SetResources(Pickable::ResourceSet* x) { m_resources = x; }
    virtual void SetActor(const ObjectReference& actor);
    virtual void Open(f64 start, f64 length, u32 set);
    virtual void Prepare(const TapeBeat& tapeStart, const TapeBeat& start);
    virtual bbool IsReady(f64 start, f64 length);
    virtual bbool IsClosed(f64 start, f64 length);
    virtual void Close(f64 start, f64 length);
    virtual void SetProvider(u32 id, ActorProvider* provider);
    virtual void OnSeek();

    void SetTime(f64 ticks);
    // Adds the clips that are between two times
    void GetClips(Vector<struct TimedClip>& clips, s32 from, s32 to, s32 offset, bbool isReversed);

    TapePlayer* GetTapePlayer() const { return m_tapePlayer; }
    s32 GetLength() const { return m_length; }
    TapeReferenceClip* GetClip() const { return static_cast<TapeReferenceClip*>(m_clip); }

private:
    f64 GetTapeTime(f64 ticks, bbool& isReversed) const;
    void UpdateLength();

    Tape* m_tape;
    TapePlayer* m_tapePlayer;
    s32 m_length;
    Scene* m_scene;
    Pickable::ResourceSet* m_resources;
    ObjectReference m_actor;
    u32 m_unk28;
};

inline u32 TapeReferenceClip::GetPlayerId() const { return TapeReferenceClipPlayer::c_id; }

}  // namespace engine

#endif  // ENGINE_TAPE_REFERENCE_CLIP_H

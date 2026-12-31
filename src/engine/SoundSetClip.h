#ifndef ENGINE_SOUND_SET_CLIP_H
#define ENGINE_SOUND_SET_CLIP_H

#include "Clip.h"
#include "ObjectReference.h"
#include "Path.h"
#include "SoundChannel.h"
#include "SoundHandle.h"

namespace engine {

class SoundComponent;

// Plays a set of music. The name is a guess
class MusicSetPlayer {
public:
    // In seconds
    f32 GetTime(Beat beat) const;
};

class SoundSetClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0x3644081C;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return new (MemoryId_Serializer) SoundSetClipPlayer; }

    SoundSetClipPlayer(Clip* clip = NULL);
    virtual ~SoundSetClipPlayer() {}

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks) {}
    virtual void Prepare();
    virtual void Release();
    virtual void Start();
    virtual void Stop();
    virtual void SetScene(Scene* scene) { m_scene = scene; }
    virtual void SetResources(Pickable::ResourceSet* x) { m_resources = x; }
    virtual void Open(f64 start, f64 length, u32 set);
    virtual void Prepare(const TapeBeat& tapeStart, const TapeBeat& start);
    virtual bbool IsReady(f64 start, f64 length);
    virtual bbool IsClosed(f64 start, f64 length);
    virtual bbool IsReset(f64 start, f64 length) { return 1; }
    virtual void Close(f64 start, f64 length);
    virtual void Reset(f64 start, f64 length) {}
    virtual void OnStop();
    virtual void OnSeek();
    virtual bbool IsSkipped() { return 1; }

    void Update(MusicSetPlayer* player, const Beat& beat);
    void Cancel();
    bbool IsPlaying() const;

private:
    enum State {
        State_None,
        State_Waiting,
        State_Started,
        State_Done,
        State_Unk4,
        State_WithoutMusic
    };

    void PlayWithoutMusic();
    void Play();
    void Play(f32 offset);
    void StopSound();
    void CreateActor();
    void RemoveActor();
    SoundComponent* GetSound() const;
    bbool IsLoaded() const;
    Actor* GetActor() const
    {
        void* object = m_actor.Get();
        return object ? static_cast<Actor*>(object) : NULL;
    }
    SoundHandle GetHandle() const { return m_sound; }

    ObjectReference m_actor;
    SoundHandle m_sound;
    Scene* m_scene;
    Pickable::ResourceSet* m_resources;
    SoundChannelMap* m_channels;
    bool m_isAdded;  // to the music
    Beat m_startBeat;
    Beat m_endBeat;
    u32 m_set;
    TapeBeat m_tapeStart;
    TapeBeat m_start;
    State m_state;
};

// Plays a sound that has an actor of its own
class SoundSetClip : public Clip {
public:
    static const u32 c_id = 0x2D8C885B;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Clip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) SoundSetClip; }

    SoundSetClip() : m_channel(SoundChannel_Unk0), m_stopsAtEnd(0), m_isCounted(0) {}
    virtual ~SoundSetClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return SoundSetClipPlayer::c_id; }
    virtual bbool IsCounted() const { return m_isCounted == 1; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const Path& GetPath() const { return m_path; }
    SoundChannel GetChannel() const { return m_channel; }
    bbool StopsAtEnd() const { return m_stopsAtEnd; }

private:
    Path m_path;
    SoundChannel m_channel;
    s32 m_stopsAtEnd;
    s32 m_isCounted;
};

}  // namespace engine

#endif  // ENGINE_SOUND_SET_CLIP_H

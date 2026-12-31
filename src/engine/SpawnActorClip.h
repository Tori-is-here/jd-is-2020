#ifndef ENGINE_SPAWN_ACTOR_CLIP_H
#define ENGINE_SPAWN_ACTOR_CLIP_H

#include "Clip.h"
#include "ObjectPath.h"
#include "Path.h"
#include "Vec.h"

namespace engine {

class SpawnActorClipPlayer : public ClipPlayer {
public:
    static const u32 c_id = 0xB13D5036;

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return ClipPlayer::IsClass(id);
    }
    virtual void* Create() const { return new (MemoryId_Serializer) SpawnActorClipPlayer; }

    SpawnActorClipPlayer(Clip* clip = NULL);
    virtual ~SpawnActorClipPlayer();

    virtual u32 GetClipId() const;
    virtual void Update(f64 ticks);
    virtual void Prepare();
    virtual void Release();
    virtual void Start();
    virtual void Stop();
    virtual void SetScene(Scene* scene) { m_scene = scene; }
    virtual void SetResources(Pickable::ResourceSet* x) { m_resources = x; }
    virtual bbool IsReady(f64 start, f64 length);

    // Whether it makes the actor with the name in the tape
    bbool IsActor(const String8& tape, const String8& name) const;
    // Makes the actor again if the clip has changed
    void Refresh();

    const ObjectReference& GetActorReference() const { return m_actor; }

private:
    void Hide();
    void Show();
    String8 GetActorName() const;
    void CreateActor();
    void RemoveActor() NEVER_INLINE;
    bbool HasActor() const;
    Actor* GetActor() const
    {
        void* object = m_actor.Get();
        return object ? static_cast<Actor*>(object) : NULL;
    }

    ObjectReference m_actor;
    Scene* m_scene;
    Pickable::ResourceSet* m_resources;
};

// Makes an actor that exists as long as the player
class SpawnActorClip : public Clip {
public:
    static const u32 c_id = 0xA247B5D3;
    static u32 GetId() { return c_id; }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Clip::IsClass(id);
    }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) SpawnActorClip; }

    SpawnActorClip();
    virtual ~SpawnActorClip() {}

    virtual ClipPlayer* CreatePlayer();
    virtual void DestroyPlayer(ClipPlayer* player) { delete player; }
    virtual u32 GetPlayerId() const { return SpawnActorClipPlayer::c_id; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    const Path& GetPath() const { return m_path; }
    const ObjectPath& GetParent() const { return m_parent; }
    const String8& GetName() const { return m_name; }
    const Vec3& GetPosition() const { return m_position; }

private:
    Path m_path;
    ObjectPath m_parent;
    String8 m_name;
    Vec3 m_position;  // from the parent
};

}  // namespace engine

#endif  // ENGINE_SPAWN_ACTOR_CLIP_H

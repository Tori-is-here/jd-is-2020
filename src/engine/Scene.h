#ifndef ENGINE_SCENE_H
#define ENGINE_SCENE_H

#include "BaseObject.h"
#include "Path.h"
#include "SmallVector.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class Actor;
class Pickable;
class RenderWorld;
class Frise;
class SubSceneActor;
class World;

// Objects that are loaded together from one file. An object of a scene can be
// a scene itself
class Scene : public BaseObject {
public:
    static const u32 c_id = 0x0C75B172;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == BaseObject::c_id;
    }
    static const char* GetTypeName();

    Scene();
    virtual ~Scene();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual Type GetType() const;

    void Load();
    void Unload();
    void Start();
    void Stop();
    void Activate();
    void Deactivate();
    void Unk3367C0();
    void Unk3370B4();
    void RemoveUnsavedActors();
    Pickable* FindObject(const String8& name) const;

    bbool IsLoaded() const { return m_loaded; }
    bbool IsActive() const { return m_active; }
    bbool IsStarted() const { return m_started; }
    const String8& GetName() const { return m_name; }
    const Path& GetPath() const { return m_path; }
    const Vector<Frise*>& GetFrises() const { return m_frises; }
    const Vector<Actor*>& GetActors() const { return m_actors; }
    const Vector<Pickable*>& GetObjects() const { return m_objects; }
    const Vector<SubSceneActor*>& GetSubScenes() const { return m_subScenes; }
    World* GetWorld() const { return m_world; }
    // The object that the scene is part of, if there is one
    SubSceneActor* GetHolder() const { return m_holder; }
    void SetHolder(SubSceneActor* x) { m_holder = x; }
    RenderWorld* GetRenderWorld() const { return m_renderWorld; }
    u32 GetUnk110() const { return m_unk110; }

private:
    struct Unk58 {
        u32 m_unk0;
        SmallVector<Handle, 2, 5> m_unk4;
    };

    Vector<Frise*> m_frises;
    Vector<Actor*> m_actors;
    Vector<Pickable*> m_unk20;
    Vector<Pickable*> m_objects;  // all of them
    String8 m_name;
    Path m_path;
    u8 m_unk5C[0x48];
    Vector<SubSceneActor*> m_subScenes;
    u32 m_loaded : 1;
    u32 m_active : 1;
    u32 m_started : 1;
    u32 m_unkB0_3 : 1;
    u32 m_unkB0_4 : 1;
    u32 m_unkB0_5 : 27;
    World* m_world;
    u8 m_unkB8[0x10];
    SubSceneActor* m_holder;
    u8 m_unkCC[0x40];
    RenderWorld* m_renderWorld;
    u32 m_unk110;
};

// The scenes that belong together, and the place of everything in them
class World : public BaseObject {
public:
    World();
    virtual ~World();

    void AddScene(Scene* scene);
    Scene* GetFirstScene() const;
    const SmallVector<Scene*, 1, 5>& GetScenes() const { return m_scenes; }

    bbool IsActive() const { return m_active; }
    bbool IsFlipped() const { return m_flip; }
    const Vec3& GetPosition() const { return m_position; }
    f32 GetAngle() const { return m_angle; }
    const Vec2& GetScale() const { return m_scale; }

private:
    String8 m_name;
    u8 m_unk14[0x18];
    u32 m_active : 1;
    u32 m_unk2C_1 : 5;
    u32 m_flip : 1;
    u32 m_loaded : 1;
    u32 m_started : 1;
    u32 m_unk2C_9 : 23;
    SmallVector<Scene*, 1, 5> m_scenes;
    Vec3 m_position;
    f32 m_angle;
    Vec2 m_scale;
};

}  // namespace engine

#endif  // ENGINE_SCENE_H

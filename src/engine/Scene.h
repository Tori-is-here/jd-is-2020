#ifndef ENGINE_SCENE_H
#define ENGINE_SCENE_H

#include "BaseObject.h"
#include "ObjectPath.h"
#include "Path.h"
#include "SmallVector.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class Actor;
class Pickable;
class RenderWorld;
class Frise;
class MetaFrieze;
class SubSceneActor;
class World;

class PlatformId {
public:
    PlatformId() {}
    explicit PlatformId(s32 id) : m_id(id) {}
    PlatformId(const PlatformId& x) : m_id(x.m_id) {}

    bbool operator==(const PlatformId& x) const { return m_id == x.m_id; }

private:
    s32 m_id;
};

// The objects that a scene only has on one platform. The names are from the
// game's scene files
struct TargetFilterList {
    bbool operator==(const TargetFilterList& x) const { return m_platform == x.m_platform; }

    PlatformId m_platform;
    Vector<String8> m_objects;
};

// Two objects of a scene that belong together. The name is a guess
struct SceneLink {
    SceneLink() : m_unk0(0), m_unk4(0)
    {
        m_unk30 = u32(-1);
        m_unk54 = u32(-1);
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 m_unk0;
    u32 m_unk4;
    Vec2 m_unk8;
    ObjectPath m_unk10;
    u32 m_unk30;
    ObjectPath m_unk34;
    u32 m_unk54;
};

// The name is from the game's scene files
class SceneConfigs {
public:
    SceneConfigs();
    ~SceneConfigs();

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);

private:
    u8 m_unk0[0x10];
};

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
    static void operator delete(void* p)
    {
        if (p)
            Free(p);
    }

    Scene();
    virtual ~Scene();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual Type GetType() const { return Type_Scene; }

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
    void Add(Pickable* object);
    // The object is removed with the others, by RemoveNow. It is also deleted if
    // wanted
    void Remove(Pickable* object, bbool isDeleted);
    void RemoveNow(bbool subScenes, bbool later);
    static bbool IsRemoving(const Pickable* object);
    // Whether everything is loaded
    bbool IsReady() const;
    // Adds the ones of the scenes in this one too
    void GetAllFrises(Vector<Frise*>& frises) const;
    // Whether the object isn't there on the platform
    bbool IsFiltered(const String8& name, const PlatformId& platform);

    bbool IsLoaded() const { return m_loaded; }
    bbool IsActive() const { return m_active; }
    bbool IsStarted() const { return m_started; }
    const String8& GetName() const { return m_name; }
    const Path& GetPath() const { return m_path; }
    const Vector<Frise*>& GetFrises() const { return m_frises; }
    const Vector<Actor*>& GetActors() const { return m_actors; }
    const Vector<Pickable*>& GetObjects() const { return m_objects; }
    void GetFrises(Vector<Frise*>& frises) const;
    const Vector<SubSceneActor*>& GetSubScenes() const { return m_subScenes; }
    World* GetWorld() const { return m_world; }
    // The object that the scene is part of, if there is one
    SubSceneActor* GetHolder() const { return m_holder; }
    void SetHolder(SubSceneActor* x) { m_holder = x; }
    RenderWorld* GetRenderWorld() const { return m_renderWorld; }
    u32 GetUnk110() const { return m_viewFamily; }
    void SetViewFamily(s32 x) { m_viewFamily = x; }
    // Gives it to the objects, also to the ones of the scenes in this one
    void UpdateViewFamily();

private:
    struct Removal {
        Removal() {}
        Removal(Pickable* object, bbool isDeleted) : m_object(object), m_isDeleted(isDeleted) {}

        Pickable* m_object;
        bbool m_isDeleted;
    };
    typedef SmallVector<Removal, 1, 5> Removals;

    void BeginSave();
    void EndSave();
    // Takes out the objects that don't belong in the file
    void HideUnsaved();
    void ShowUnsaved();
    void RegisterObjects();
    void RemoveFrise(Frise* object, bbool isDeleted);
    void RemoveMetaFrieze(MetaFrieze* object, bbool isDeleted);
    void RemoveActor(Actor* object, bbool isDeleted);
    void ProcessRemovals(bbool later);
    void RemoveAll();

    Vector<Frise*> m_frises;
    Vector<Actor*> m_actors;
    Vector<MetaFrieze*> m_metaFriezes;
    Vector<Pickable*> m_objects;  // all of them
    String8 m_name;
    Path m_path;
    Removals m_removedFrises;
    Removals m_removedActors;
    Removals m_removedMetaFriezes;
    Vector<SubSceneActor*> m_subScenes;
    u32 m_loaded : 1;
    u32 m_active : 1;
    u32 m_started : 1;
    u32 m_isHandleRemoved : 1;
    u32 m_isMounted : 1;
    u32 m_unkB0_5 : 27;
    World* m_world;
    SceneConfigs m_configs;
    SubSceneActor* m_holder;
    // While the scene is saved
    Vector<Frise*> m_unsavedFrises;
    Vector<Actor*> m_unsavedActors;
    u32 m_unkE4;
    Vector<TargetFilterList> m_filters;
    Vector<Path> m_unkF4;
    Vector<SceneLink> m_links;
    RenderWorld* m_renderWorld;
    s32 m_viewFamily;  // the name is from the game's scene files
};

// The scenes that belong together, and the place of everything in them
class World : public BaseObject {
public:
    World();
    virtual ~World();

    void AddScene(Scene* scene);
    void RemoveScene(Scene* scene);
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

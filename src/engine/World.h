#ifndef ENGINE_WORLD_H
#define ENGINE_WORLD_H

#include "Actor.h"
#include "BaseObject.h"
#include "Path.h"
#include "Scene.h"
#include "SmallVector.h"
#include "String8.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class Frise;

// The scenes that belong together, and the place of everything in them
class World : public BaseObject {
public:
    static const u32 c_id = 0xC5218963;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == BaseObject::c_id;
    }

    World();
    virtual ~World();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void* Create() const { return new (MemoryId_Serializer) World; }

    void Load();
    void Start();
    void Stop();
    void Unload();
    // Removes the objects that wait for it
    void RemoveNow();
    void Unk33AA44(f32 time);
    void Unk33AA68();
    // Starts all objects again. Reads their files again too if wanted
    void Reset(bbool reload);
    // Whether everything is loaded
    bbool IsReady() const;
    // The one that has all others in it
    Scene* GetFirstScene() const;
    void AddScene(Scene* scene);
    void RemoveScene(Scene* scene);
    void SetActive(bbool x);
    void PrepareFrises();

    const SmallVector<Scene*, 1, 5>& GetScenes() const { return m_scenes; }
    bbool IsActive() const { return m_active; }
    bbool IsUnk2C_3() const { return m_unk2C_3; }
    bbool IsLoading() const { return m_unk2C_4; }
    void SetLoading(bbool x) { m_unk2C_4 = x; }
    void SetStopping(bbool x) { m_isStopping = x; }
    bbool IsStarted() const { return m_started; }
    bbool IsFlipped() const { return m_flip; }
    void SetFlip(bbool x) { m_flip = x; }
    void SetPath(const Path& x) { m_path = x; }
    bbool IsLoaded() const { return m_loaded; }
    const Vec3& GetPosition() const { return m_position; }
    void SetPosition(const Vec3& x) { m_position = x; }
    f32 GetAngle() const { return m_angle; }
    void SetAngle(f32 x) { m_angle = x; }
    const Vec2& GetScale() const { return m_scale; }
    void SetScale(const Vec2& x) { m_scale = x; }

private:
    String8 m_name;
    Path m_path;
    u32 m_active : 1;
    u32 m_unk2C_1 : 1;
    u32 m_unk2C_2 : 1;
    u32 m_unk2C_3 : 1;
    u32 m_unk2C_4 : 1;
    u32 m_isStopping : 1;
    u32 m_flip : 1;
    u32 m_loaded : 1;
    u32 m_started : 1;
    u32 m_isHandleRemoved : 1;
    u32 m_unk2C_10 : 22;
    SmallVector<Scene*, 1, 5> m_scenes;
    Vec3 m_position;
    f32 m_angle;
    Vec2 m_scale;
    Vector<ObjectPath> m_unk5C;
    // While the world is reset
    Vector<Actor::SavedState> m_savedActors;
    Vector<Frise*> m_savedFrises;
    Vector<Pickable*> m_objects;
};

}  // namespace engine

#endif  // ENGINE_WORLD_H

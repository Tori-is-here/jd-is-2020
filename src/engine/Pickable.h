#ifndef ENGINE_PICKABLE_H
#define ENGINE_PICKABLE_H

#include "Aabb.h"
#include "BaseObject.h"
#include "Engine.h"
#include "ObjectReference.h"
#include "Path.h"
#include "Vec.h"

namespace engine {

class Actor;
class ActorBinding;
class ActorTemplate;
class Cell;
class GameEvent;
class ObjectPath;
class Scene;
class World;

// An object of a scene that can be picked in the editor
class Pickable : public BaseObject {
public:
    static const u32 c_id = 0x2371CC09;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == BaseObject::c_id;
    }

    struct ResourceSet {
        ResourceSet();
        ~ResourceSet();

        u8 m_unk0[0x18];
    };

    Pickable();
    virtual ~Pickable();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void Serialize(Serializer& serializer, u32 flags) {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Remove();
    virtual void GetSceneTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const;
    virtual void GetBaseTransform(Vec3& position, f32& angle, bbool& flip, Vec2& scale) const;
    virtual void Load(u32 mode);
    virtual void Start(bbool unk);
    virtual void Stop(bbool unk);
    virtual void Prepare(bbool enabled, u32 mode);
    virtual void LoadResources();
    virtual void Unload(bbool unk);
    virtual bbool Unk48() { return 0; }
    virtual void Update(f32 time) {}
    virtual void Draw(void* unk) {}
    virtual void OnEvent(GameEvent* event) {}
    virtual void Activate();
    virtual void Deactivate();
    virtual void Unk60();
    virtual void Unk64();
    virtual void Unk68() {}
    virtual void Unk6C();
    virtual void Unk70() {}
    virtual void OnMoved(const Vec3& from) {}
    virtual void OnDepthChanged(f32 from) {}
    virtual void OnTurned(f32 from) {}
    virtual void OnScaleChanged(const Vec2& from) {}
    virtual void Unk84() {}
    virtual void LoadTemplate() = 0;

    bbool IsLoaded() const { return m_unk8_7; }
    bbool GetUnk8_8() const { return m_unk8_8; }
    bbool IsLoadStarted() const { return m_loaded; }
    // Whether the scene is going to remove it
    bbool IsInRemovals() const { return m_unk8_13; }
    void SetInRemovals(bbool x) { m_unk8_13 = x; }
    Path& GetTemplatePath() { return m_templatePath; }
    const Path& GetTemplatePath() const { return m_templatePath; }
    void SetTemplatePath(const Path& x) { m_templatePath = x; }
    // Whether it is going to be deleted in the background
    bbool IsUnk8_14() const { return m_unk8_14; }
    void SetUnk8_14() { m_unk8_14 = 1; }
    void SetUnk8_21(u32 x) { m_unk8_21 = x; }
    // Doesn't change the depth
    void SetInitialPosition2(const Vec2& x) { m_initialPosition = x; }
    void SetInitialFlip(bbool x) { m_initialFlip = x; }
    void SetInitialScale(const Vec2& x);
    bbool IsRemoved() const { return m_isRemoved; }
    void SetRemoved(bbool x) { m_isRemoved = x; }
    bbool IsSaved() const { return m_isSaved; }
    bbool IsEnabled() const { return m_enabled; }
    const Vec3& GetPosition() const { return m_position; }
    const Vec2& GetPosition2() const { return reinterpret_cast<const Vec2&>(m_position); }
    f32 GetDepth() const { return m_position.m_z; }
    f32 GetAngle() const { return m_angle; }
    f32 GetInitialAngle() const { return m_initialAngle; }
    const Vec2& GetScale() const { return m_scale; }
    const Vec2& GetInitialScale() const { return m_initialScale; }
    bbool IsFlipped() const { return m_flip; }
    void Disable() { m_enabled = 0; }
    void Enable() { m_enabled = 1; }
    void SetSaved(bbool x) { m_isSaved = x; }
    bbool GetUnk8_6() const { return m_unk8_6; }
    bbool IsStarted() const { return m_started; }
    bbool IsActive() const { return m_active; }
    bbool IsRemoving() const { return m_isRemoving; }
    bbool HaveBoundsChanged() const { return m_boundsChanged; }
    const String8& GetName() const { return m_name; }
    u32 GetNameId() const;
    const Box& GetBounds() const { return m_bounds; }
    // Without the depth
    Aabb GetFlatBounds() const
    {
        return Aabb(reinterpret_cast<const Vec2&>(m_bounds.GetMin()), reinterpret_cast<const Vec2&>(m_bounds.GetMax()));
    }
    ActorTemplate* GetTemplate() const { return m_template; }
    bbool IsUnk8_8() const { return m_unk8_8; }
    ResourceSet* GetResources() { return &m_resources; }
    World* GetWorld() const;
    void SetScene(Scene* x);
    Scene* GetScene() const { return m_scene; }
    Cell* GetCell() const { return m_cell; }
    void SetCell(Cell* x);

    static Pickable* Find(const ObjectPath* path);
    Pickable* FindObject(const ObjectPath* path);
    // The path from one object to the other. Returns whether there is one
    static bbool MakePath(Pickable* from, Pickable* to, ObjectPath* path);
    // The path from the first scene of the world
    static void FindName(Pickable* object, ObjectPath* path);

    void Unk18();
    void Unk31824C();
    void Unk3182B0();
    void AddToBounds(const Aabb& bounds);
    void AddToBounds(const Box& bounds);
    void SetBounds(const Box& bounds);
    void SetBounds(const Aabb& bounds);
    void SetUpdateMode(u32 mode);
    void Unk315C4C(bbool unk);
    Vec3 GetInitialPosition() const { return Vec3(m_initialPosition.m_x, m_initialPosition.m_y, m_initialDepth); }
    void SetInitialPosition(const Vec3& x);
    void SetInitialAngle(f32 x);
    // From the ones in the world. The depth is only set if keepsDepth is 0
    void SetInitialTransform(const Vec3& position, f32 angle, bbool flip, bbool keepsDepth);
    // From a position that is relative to this object
    void ToWorld(Vec3& x) const;
    void ToWorld(Vec2& x) const;
    void ToLocal(Vec2& x) const;
    void SetPosition(const Vec3& x, bbool unk1, bbool unk2, bbool unk3);
    void SetAngle(f32 x, bbool unk1, bbool unk2);
    void MoveTo(const Vec3& x);
    void MoveTo(const Vec2& x);
    void TurnTo(f32 x);
    void UpdateTransform();
    void Unk318550();
    void Unk3185A8();
    // Returns whether everything is loaded
    bbool Unk318610();
    void SetName(const String8& name);
    Vec3 GetInitialScenePosition() const;
    Vec3 GetScenePosition() const;
    f32 GetInitialSceneAngle() const;
    f32 GetSceneAngle() const;
    void SetScenePosition(const Vec3& x);
    void SetScenePosition(const Vec2& x);
    void SetSceneAngle(f32 x);
    void SetScale(const Vec2& x);
    void SetFlip(bbool x);
    Vec2 GetInitialSceneScale() const;
    void SetInitialSceneScale(const Vec2& x, bbool unk, Scene* scene);
    bbool GetInitialSceneFlip() const;
    void SetInitialSceneFlip(bbool x, bbool unk, Scene* scene);

protected:
    u32 m_isRemoved : 1;
    u32 m_isSaved : 1;
    u32 m_loaded : 1;
    u32 m_unk8_3 : 1;
    u32 m_started : 1;
    u32 m_active : 1;
    u32 m_unk8_6 : 1;
    u32 m_unk8_7 : 1;
    u32 m_unk8_8 : 1;
    u32 m_unk8_9 : 1;
    u32 m_unk8_10 : 1;
    u32 m_isRemoving : 1;
    u32 m_unk8_12 : 1;
    u32 m_unk8_13 : 1;
    u32 m_unk8_14 : 1;
    u32 m_unk8_15 : 1;
    u32 m_unk8_16 : 1;
    u32 m_boundsChanged : 1;
    u32 m_enabled : 1;
    u32 m_initialFlip : 1;
    u32 m_flip : 1;
    u32 m_unk8_21 : 3;
    u32 m_unk8_24 : 8;
    String8 m_name;
    u32 m_unk18;
    Box m_bounds;
    Vec3 m_position;
    Vec2 m_initialPosition;
    f32 m_initialDepth;
    f32 m_initialAngle;
    f32 m_angle;
    Vec2 m_initialScale;
    Vec2 m_scale;
    ActorTemplate* m_template;
    Path m_templatePath;
    Scene* m_scene;
    Cell* m_cell;
    ResourceSet m_resources;
};

}  // namespace engine

#endif  // ENGINE_PICKABLE_H
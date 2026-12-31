#ifndef ENGINE_SUB_SCENE_ACTOR_H
#define ENGINE_SUB_SCENE_ACTOR_H

#include "Actor.h"
#include "Scene.h"

namespace engine {

// An actor that is a whole scene. The names of the members are from the game's
// scene files
class SubSceneActor : public Actor {
public:
    static const u32 c_id = 0x4FA40F09;

    // The views that show the objects of the scene
    enum ViewType {
        ViewType_Unk0,
        ViewType_Unk1,
        ViewType_All,
        ViewType_None
    };

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Actor::IsClassId(id);
    }

    SubSceneActor();
    virtual ~SubSceneActor();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return ::new (MemoryId_Serializer) SubSceneActor; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Load(u32 mode);
    virtual void Start(bbool unk);
    virtual void Stop(bbool unk);
    virtual void Unload(bbool unk);
    virtual void Update(f32 time);
    virtual void Activate();
    virtual void Deactivate();
    virtual void OnMoved(const Vec3& from);
    virtual void OnDepthChanged(f32 from);
    virtual void OnTurned(f32 from);
    virtual void OnScaleChanged(const Vec2& from);
    virtual void Unk84();
    virtual void SendToAll(GameEvent* event);
    virtual bbool IsDepthForced() const { return m_isDepthForced; }

    void SetSubScene(Scene* scene);
    Scene* GetSubScene() const;
    bbool IsSinglePiece() const { return m_isSinglePiece; }
    void UpdateBounds();
    bbool IsEmbedded() const { return m_isEmbedded; }
    Path& GetPath() { return m_path; }
    void SetPath(const Path& x) { m_path = x; }
    String8 GetDisplayName() const;
    void SetDepthForced(bbool x);
    void RemoveUnsavedActors();
    void SetViews(Pickable* object) const;
    const Vector<Actor*>& GetActors() const;
    // Whether the object is part of an actor that is treated as one object
    static bbool IsInSinglePiece(const Pickable* object);

private:
    void UpdatePath();
    // These change all objects of the scene
    void MoveObjects(const Vec3& change, bbool initial);
    void TurnObjects(f32 change, bbool initial, const Vec3* center);
    void ScaleObjects(const Vec2& change, bbool initial);
    void FlipObjects();

    bbool m_isEmbedded;  // the scene is in the same file
    bbool m_ignoreSave;
    bbool m_isSinglePiece;
    Path m_path;
    Scene* m_subScene;
    ViewType m_viewType;
    bbool m_isDepthForced;
    bbool m_directPicking;
    Box m_sceneBounds;
};

}  // namespace engine

#endif  // ENGINE_SUB_SCENE_ACTOR_H

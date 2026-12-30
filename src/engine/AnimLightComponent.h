#ifndef ENGINE_ANIM_LIGHT_COMPONENT_H
#define ENGINE_ANIM_LIGHT_COMPONENT_H

#include "Animation.h"
#include "AnimationMesh.h"
#include "GraphicComponent.h"
#include "Map.h"
#include "Serializer.h"
#include "Singleton.h"

namespace engine {

class AnimLightComponent;
class AnimLightComponent_Template;

// Work that another thread can do
class Task {
public:
    Task() : m_unk4(0), m_unk10(0) { memset(m_unk8, 0, sizeof(m_unk8)); }

    virtual ~Task() {}
    virtual s32 Unk0C() { return 0; }
    virtual void Run() {}
    virtual void Unk14() {}

    void SetUnk4(bbool x) { m_unk4 = x; }

private:
    bbool m_unk4;
    u8 m_unk8[8];
    u32 m_unk10;
};

class TaskManager : public Singleton<TaskManager> {
public:
    void Add(Task* task);
};

// Moves the bones of an animation, and then what is drawn with them
struct AnimationWork {
    AnimationWork() : m_component(NULL), m_updateBones(0), m_updateMesh(0) {}
    AnimationWork(AnimLightComponent* component, bbool updateBones, bbool updateMesh)
        : m_component(component), m_updateBones(updateBones), m_updateMesh(updateMesh != 0)
    {
    }

    static void Run(AnimLightComponent* component, bbool updateBones, bbool updateMesh);
    void Run();

    AnimLightComponent* m_component;
    bbool m_updateBones;
    bbool m_updateMesh;
};

class AnimationTask : public Task {
public:
    virtual s32 Unk0C();
    virtual void Run();

    void SetWork(const AnimationWork& x) { m_work = x; }

private:
    AnimationWork m_work;
};

// Something that plays animations
class AnimationPlayer {
public:
    virtual ~AnimationPlayer() {}
    virtual void Play(const StringId& name) = 0;
    virtual bbool HasFinished() = 0;
    virtual void UnkF4() = 0;
    virtual u32 GetPlayingCount() = 0;
    virtual void UnkFC() = 0;
};

// Two names that belong together
struct NamePair {
    static const char* GetTypeName() { return NULL; }

    void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            serializer.SerializeId(NULL, m_from);
            serializer.SerializeId(NULL, m_to);
            serializer.EndObject();
        }
    }

    StringId m_from;
    StringId m_to;
};

// Shows an animation
class AnimLightComponent : public GraphicComponent, public AnimationPlayer {
public:
    static const u32 c_id = 0xA6E4EFBA;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent::IsClassId(id);
    }

    // One of the animations that are mixed
    struct Playing {
        Playing() : m_weight(1.0f), m_unk24(1) {}
        Playing(const PlayedAnimation& animation, f32 weight, bbool unk) : m_animation(animation), m_weight(weight), m_unk24(unk) {}

        static const char* GetTypeName() { return NULL; }
        void Serialize(Serializer& serializer, u32 flags)
        {
            serializer.BeginClass(sizeof(*this), 4);
            if (serializer.BeginItem(NULL, 0))
            {
                SerializeMember(serializer, m_animation, flags);
                serializer.SerializeF32(NULL, m_weight);
                serializer.SerializeS32(NULL, m_unk24);
                serializer.EndObject();
            }
        }

        PlayedAnimation m_animation;
        f32 m_weight;
        bbool m_unk24;
    };

    AnimLightComponent();
    virtual ~AnimLightComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimLightComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return m_template != NULL; }
    virtual void Update(f32 time);
    virtual void Draw(void* view);
    virtual void Load(u32 mode);
    virtual void OnReload();
    virtual void Unload();
    virtual void ReceiveEvent(GameEvent* event);
    virtual void Unk88();
    virtual void Unk8C();
    virtual void Unk94(bbool& x);
    virtual Aabb GetBounds() const;
    virtual Vec2 GetOffset() const;
    virtual void UpdateActorBounds();
    virtual void UpdateAnimations(f32 time);
    virtual void UpdateMesh()
    {
        m_mesh->m_unk98.Unk20265C(m_mesh, 1);
        m_mesh->m_unk50.Unk1F37B4(m_mesh);
    }
    // Whether there is something to show
    virtual bbool UpdateBlend();
    virtual bbool OnBonesUpdated() { return 1; }
    // Whether the bones can't wait for another thread
    virtual bbool NeedsBonesNow() const;
    // blend is in frames, or -1 for what the template says
    virtual void SetNext(const StringId& name, u32 blend);
    virtual void PlayDefault();
    virtual void Restart();
    virtual bbool IsFinished();
    virtual bbool IsOnGround() const;
    virtual void Play(const StringId& name);
    virtual bbool HasFinished();
    virtual void UnkF4();
    virtual u32 GetPlayingCount();
    virtual void UnkFC() {}
    virtual void ApplyNext();

    bbool IsReady() const;
    // Its place, or -1
    u32 FindBone(const StringId& name) const;
    Bone* GetBone(u32 i);
    Polyline* FindPolyline(const StringId& name, bbool unk);
    void SendEvents();
    AnimationMesh* GetMesh() const { return m_mesh; }
    AnimationSet* GetAnimationSet() { return &m_set; }
    const StringId& GetDefaultAnimation() const;
    void ClearAnimations();
    s32 AddAnimation(const StringId& name, f32 weight, bbool unk);
    void UpdateStates();
    void SetSpeed(f32 x);
    void SetFrame(AnimationEvents* events, f32 frame);
    void SetLooped(bbool x);

    bbool IsPlaying() const { return m_playing.size() != 0; }
    f32 GetAlpha() const { return m_alpha; }
    const Color& GetColor() const { return m_color; }
    void SetHasBoundActors()
    {
        m_hasBoundActors = 1;
        m_forceBones = 1;
    }

protected:
    const AnimLightComponent_Template* GetTemplate() const;
    bbool IsVisible() const { return m_isInView && m_isShown; }
    bbool NeedsBones() const;
    bbool NeedsBonesAtOnce() const;

    void CopyNames();
    void ApplySettings();
    void CreateMesh();
    void DeleteMeshes();
    void UpdateMeshBounds();
    bbool PrepareMesh();
    void Refresh();
    Aabb GetCurrentBounds() const;
    void UpdateVisibility();
    void UpdateColor();
    void DrawLayer(void* view, u32 index, f32 depth);
    void ResetColor();
    void OnShow(EventShow* event);
    void PlayNext();
    void ResetFlags();
    void UpdateFlags(const PlayedAnimation& animation);
    s32 AddAnimation(const PlayedAnimation& animation, f32 weight, bbool unk);
    bbool IsAnyFinished() const;
    void StartBlend(u32 frames);
    bbool IsBoneVisible(u32 i) const;
    Vec2 GetScale() const;
    Vec3 GetPosition() const;
    f32 GetAngle() const;
    bbool SetSkin(StringId name);
    bbool GetBonePosition(u32 i, Vec2& position) const;
    bbool GetBonePosition(u32 i, Vec3& position) const;
    bbool GetBoneDirection(u32 i, Vec2& direction) const;

    AnimationEvents m_events;
    Vector<Playing> m_playing;
    Vector<AnimationState> m_states;
    AnimationSet m_set;
    Path m_path;
    u32 m_meshFormat;
    AnimationMesh* m_mesh;
    Vector<AnimationMeshLayer*> m_layers;
    u32 m_unk1E0;
    f32 m_frameTime;
    Aabb m_bounds;
    Vec2 m_offset;
    StringId m_next;
    u32 m_nextBlend;
    bbool m_isFlipped;
    s32 m_rootBone;
    Color m_color;
    Color m_startColor;
    Color m_endColor;
    f32 m_blendFrames;
    u32 m_isLoaded : 1;
    u32 m_unk244_1 : 1;
    u32 m_isShown : 1;
    u32 m_unk244_3 : 1;
    u32 m_isRunning : 1;
    u32 m_isLooped : 1;
    u32 m_unk244_6 : 1;
    u32 m_unk244_7 : 1;
    u32 m_hasPatchBounds : 1;
    u32 m_ignoresUnk254 : 1;
    u32 m_isInView : 1;
    u32 m_forceBones : 1;
    u32 m_hasBoundActors : 1;
    u32 m_unk244_13 : 1;
    u32 m_unk244_14 : 1;
    f32 m_time;
    f32 m_startPosition;
    AnimationTask* m_task;
    u32 m_unk254;
    Vector<NamePair> m_names;
    Map<StringId, StringId> m_nameMap;
    Vec2 m_scale;
    u32 m_unk284;
    String8 m_unk288;
    StringId m_skinName;
    s32 m_skin;
    StringId m_defaultAnimation;
    u32 m_unk2A0;
};

class AnimLightComponent_Template : public GraphicComponent_Template {
public:
    static const u32 c_id = 0xA3557351;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return GraphicComponent_Template::IsClassId(id);
    }

    AnimLightComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimLightComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) AnimLightComponent; }
    virtual u32 GetComponentId() const { return AnimLightComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~AnimLightComponent_Template() {}

    u32 GetBlendFrames() const { return m_blendFrames; }
    f32 GetBackDepth() const { return m_backDepth; }
    f32 GetFrontDepth() const { return m_frontDepth; }

    bbool m_isOnGround;
    bbool m_isSmooth;  // shows the animation between its frames
    bbool m_unk1B8;
    u32 m_blendFrames;
    StringId m_boundsPatch;
    AnimationSet_Template m_set;
    StringId m_defaultAnimation;
    StringId m_defaultSkin;
    Color m_color;
    bbool m_isFlipped;
    f32 m_backDepth;
    f32 m_frontDepth;
    f32 m_unk2B4;
    f32 m_layerDepth;
    bbool m_needsBonesNow;
    bbool m_keepsAnimations;
    bbool m_forceBones;
    bbool m_sendsUpdates;
    Vec2 m_scale;
    Vector<NamePair> m_names;
};

inline const AnimLightComponent_Template* AnimLightComponent::GetTemplate() const
{
    return static_cast<const AnimLightComponent_Template*>(m_template);
}

inline const StringId& AnimLightComponent::GetDefaultAnimation() const { return GetTemplate()->m_defaultAnimation; }

inline bbool AnimLightComponent::NeedsBones() const { return m_forceBones || GetTemplate()->m_forceBones; }

inline bbool AnimLightComponent::NeedsBonesAtOnce() const
{
    return GetTemplate()->m_needsBonesNow || m_unk244_3 || m_events.GetSize() || m_hasBoundActors;
}

inline bbool AnimLightComponent::IsOnGround() const { return GetTemplate()->m_isOnGround; }

}  // namespace engine

#endif  // ENGINE_ANIM_LIGHT_COMPONENT_H

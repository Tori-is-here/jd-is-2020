#ifndef ENGINE_CAMERA_CONTROLLER_H
#define ENGINE_CAMERA_CONTROLLER_H

#include "Aabb.h"
#include "CameraShakeConfig.h"
#include "FixedVector.h"
#include "GameEvent.h"
#include "ObjectReference.h"
#include "SmallVector.h"
#include "Vec.h"

namespace engine {

class Actor;
class Camera;
class CameraModifierComponent;
class EventRegisterCameraSubject;

// Where a camera is and how it sees
struct CameraView {
    CameraView()
        : m_position(Vec3(0.0f, 0.0f, 10.0f)), m_direction(-Vec3::c_zAxis), m_up(Vec3::c_yAxis), m_fieldOfView(0.43633f),
          m_distance(13.0f), m_unk2C(0.0f), m_unk30(0)
    {
    }

    Vec3 m_position;
    Vec3 m_direction;
    Vec3 m_up;
    f32 m_fieldOfView;
    f32 m_distance;  // from what it looks at
    f32 m_unk2C;
    u32 m_unk30;
};

// Something that can move the camera
class CameraController {
public:
    virtual ~CameraController() {}

    virtual void GetView(CameraView& view) = 0;
    virtual void Teleport(const Vec3& position) {}
    virtual Actor* GetActor() const { return NULL; }
    virtual void Send(GameEvent* event) {}
    virtual void Update(f32 time) {}
    // Whether it works even if its actor doesn't
    virtual bbool IsAlwaysActive() { return 0; }
    virtual bbool Unk24() { return 0; }
};

// Something that the camera has to show
struct CameraSubject {
    struct Unk14 {
        Unk14() : m_unk0(0), m_unk4(0) {}

        u32 m_unk0;
        u32 m_unk4;
    };

    CameraSubject() : m_unk4(0), m_time(0.0f), m_isAlwaysShown(1), m_unk10(0), m_unk1C(0) {}
    CameraSubject(const ObjectReference& object, f32 time, bbool isAlwaysShown, u32 unk10)
        : m_unk4(0), m_unk1C(0)
    {
        m_object = object;
        m_time = time;
        m_isAlwaysShown = isAlwaysShown;
        m_unk10 = unk10;
    }

    ObjectReference m_object;
    u32 m_unk4;
    f32 m_time;
    bbool m_isAlwaysShown;  // even if its scene isn't active
    u32 m_unk10;
    Unk14 m_unk14;
    u32 m_unk1C;
};

// Moves a camera as its controllers say. A new one takes over little by little
class CameraControllerManager : public EventListener {
public:
    enum Camera {
        Camera_Main = 1,
        Camera_Remote = 2,
        Camera_Both = Camera_Main | Camera_Remote
    };

    CameraControllerManager();
    virtual ~CameraControllerManager();

    virtual void ReceiveEvent(GameEvent* event);
    virtual String8 GetListenerName() { return "CameraControllerManager"; }
    virtual void Update(f32 time);
    // teleport: whether the camera goes to the first subject at once
    virtual void AddSubject(ObjectReference object, f32 time, bbool isAlwaysShown, bbool teleport, u32 unk10);
    virtual void RemoveSubject(ObjectReference object);
    // Ends all movements
    virtual void Reset();

    // The manager of a camera, if there is one
    static CameraControllerManager* Get(u32 camera);
    static void RemoveSubject(u32 cameras, const ObjectReference& object);
    static void DeleteAll();
    static void Start(u32 cameras);
    // Forgets what the cameras did before, too
    static void Restart(u32 cameras, const Vec3& position);
    // Moves the cameras to a place at once
    static void Teleport(u32 cameras, const Vec3& position);
    static void SetStopped(u32 cameras, bbool x);
    static void ClearSubjects(u32 cameras);
    static void Update(u32 cameras, f32 time);

    void Add(CameraController* controller);
    void Remove(CameraController* controller);
    bbool IsCurrent(CameraController* controller);
    // The times are in seconds
    void Activate(CameraController* controller, f32 time);
    void Deactivate(CameraController* controller, f32 time);
    CameraController* GetCurrent();

    void RemoveModifier(CameraModifierComponent* modifier);
    void AddModifier(CameraModifierComponent* modifier);
    bbool GetUnk58(Vec2& result, const Vec3& position);

private:
    // How much a controller moves the camera. The weights go up and down softly
    struct Entry {
        Entry(CameraController* controller)
            : m_controller(controller), m_target(0.0f), m_unk8(0.0f), m_weight(0.0f), m_velocity(Vec3::c_zero), m_order(0)
        {
            m_view.m_position = Vec3::c_infinity;
        }

        bbool IsCurrent() const { return 1.0f == m_target; }
        bbool IsUsed() const { return m_weight > 0.00001f; }
        void UpdateWeight(const f32& blend)
        {
            m_unk8 += (m_target - m_unk8) * blend;
            m_weight += (m_unk8 - m_weight) * blend;
        }

        CameraController* m_controller;  // NULL after it was removed
        f32 m_target;
        f32 m_unk8;
        f32 m_weight;
        CameraView m_view;
        Vec3 m_velocity;
        u32 m_order;  // the last one that was activated has the highest
    };

    // What the camera showed before
    struct SavedState {
        SavedState() : m_target(0.0f), m_unk4(0.0f), m_weight(0.0f) {}

        bbool IsCurrent() const { return 1.0f == m_target; }
        void UpdateWeight(const f32& blend)
        {
            m_unk4 += (m_target - m_unk4) * blend;
            m_weight += (m_unk4 - m_weight) * blend;
        }

        f32 m_target;
        f32 m_unk4;
        f32 m_weight;
        CameraView m_view;
        SmallVector<CameraSubject, 1, 5> m_subjects;
    };

    // An object that moves with the camera
    struct Attached {
        ObjectReference m_object;
        bbool m_movesInitialPosition;
    };

    void Start() NEVER_INLINE;
    engine::Camera* GetCamera();
    void SetChecksDistance(bbool x);
    void UpdateView(f32 time);
    void ClearFlags();
    void ClearSubjectStates();
    void UpdateShake(f32 time);
    void MoveAttached();
    void ApplyView();
    void Restart(const Vec3& position);
    void StartShake(const StringId& name);
    void StopShake()
    {
        m_shake = CameraShake();
        m_shakeTime = 0.0f;
    }
    void ActivateNext(f32 time, const Entry* except);
    Entry* GetCurrentEntry();
    void ClearSubjects() NEVER_INLINE;
    void RemoveLostSubjects();
    s32 FindSubject(ObjectReference object) const;
    u32 CountSubjects() const;
    bbool IsActive(CameraController* controller);
    void UpdateModifiers();
    void UpdateSubjects();
    void ApplyModifiers(CameraView& view);
    void ApplyLimits(const Aabb& limits, f32 distance, CameraView& view);
    void GetVisibleArea(Aabb& area, f32 distance);
    void UpdateVisibleArea();
    void OnRegisterSubject(EventRegisterCameraSubject* event);
    void RestoreSaved(f32 time);
    void TeleportToSaved();
    void UpdateSavedWeight();
    CameraModifierComponent* FindModifier(const Aabb& area, f32 depth);
    Entry* FindEntry(CameraController* controller);

    static FixedVector<CameraControllerManager*, 1> s_managers;

    f32 m_aspectRatio;
    u32 m_unk8;
    bbool m_subjectsReset;
    bbool m_wasReset;
    CameraView m_view;
    Vec3 m_velocity;
    Aabb m_visibleArea;
    f32 m_unk64;
    u32 m_camera;
    f32 m_blend;  // how much of the way the weights go in a frame
    u32 m_nextOrder;
    SavedState m_saved;
    SmallVector<Entry, 1, 5> m_entries;
    SmallVector<CameraModifierComponent*, 1, 5> m_modifiers;
    SmallVector<CameraModifierComponent*, 1, 5> m_activeModifiers;
    SmallVector<CameraSubject, 1, 5> m_subjects;
    SmallVector<CameraSubject, 1, 5> m_activeSubjects;
    bbool m_modifiersChanged;
    bbool m_subjectsChanged;
    bbool m_subjectsUpdated;
    bbool m_stopped;
    f32 m_lastDistance;
    bbool m_checksDistance;
    bbool m_ignoresShake;
    bbool m_unk1EC;
    f32 m_shakeTime;  // how much is left
    CameraShake m_shake;
    CameraShakeConfig_Template* m_shakeConfig;
    SmallVector<Attached, 1, 5> m_attached;
    Vec3 m_lastPosition;
    Vec3 m_movement;
};

}  // namespace engine

#endif  // ENGINE_CAMERA_CONTROLLER_H

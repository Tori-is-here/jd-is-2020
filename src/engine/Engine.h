#ifndef ENGINE_ENGINE_H
#define ENGINE_ENGINE_H

#include "Aabb.h"
#include "CameraFeed.h"
#include "Color.h"
#include "CommandArgs.h"
#include "ObjectFactory.h"
#include "ObjectReference.h"
#include "Path.h"
#include "Plane.h"
#include "Random.h"
#include "Singleton.h"
#include "SoundHandle.h"
#include "SystemAdapter.h"
// The order of these two is the order of their s_instance
#include "InputEvents.h"
#include "Tree.h"
#include "Thread.h"
#include "ThreadFactory.h"
#include "Vec.h"

#include <revolution/os.h>

namespace engine {

class View;

class BaseFile;
class DownloadFile;
class OnlineFile;
struct FileError;
class FileManager;
class FileServer;
class FogBox;
class Actor;
class World;
class GfxAdapter;
class InputAdapter;
class InputManager;
class FileCache;
class Object2D8;
class Object2DC;
class Object2E0;
class Object2E4;
class Object2E8;
class Object2EC;
class VideoManager;
class PleoComponent;
class PleoTextureGraphicComponent;
class Object2F4;
class Object2F8;
class Object300;
class EventSender;
class Object30C;
class Object314;
struct ResourceKey;
class Object324;
class Object328;
class SpawnInfoReference;
class LoadTask;
class SoundSetClipPlayer;
class InputEvents;
class SoundComponent;
struct SoundDescriptor_Template;
class SoundManager;
class Clip;
class ClipPlayer;
class TapePlayer;
class MusicTrackData;
class MusicTrackPlayers;
class SoundPlayers;
class Texture;
class Music;

inline InputEvents* GetInputEvents() ALWAYS_INLINE;
inline InputEvents* GetInputEvents() { return Singleton<InputEvents>::s_instance; }
inline Object328* GetUnk328() ALWAYS_INLINE;
inline Object328* GetUnk328() { return Singleton<Object328>::s_instance; }
inline Object324* GetUnk324() ALWAYS_INLINE;
inline Object324* GetUnk324() { return Singleton<Object324>::s_instance; }
inline FileManager* GetFiles() ALWAYS_INLINE;
inline FileManager* GetFiles() { return Singleton<FileManager>::s_instance; }
inline FileServer* GetFileServer() ALWAYS_INLINE;
inline FileServer* GetFileServer() { return Singleton<FileServer>::s_instance; }
inline GfxAdapter* GetGfx() ALWAYS_INLINE;
inline GfxAdapter* GetGfx() { return Singleton<GfxAdapter>::s_instance; }
inline Object314* GetUnk314() ALWAYS_INLINE;
inline Object314* GetUnk314() { return Singleton<Object314>::s_instance; }
inline ThreadFactory* GetThreadFactory() ALWAYS_INLINE;
inline ThreadFactory* GetThreadFactory() { return Singleton<ThreadFactory>::s_instance; }
inline Object30C* GetUnk30C() ALWAYS_INLINE;
inline Object30C* GetUnk30C() { return Singleton<Object30C>::s_instance; }
inline SoundManager* GetSound() ALWAYS_INLINE;
inline SoundManager* GetSound() { return Singleton<SoundManager>::s_instance; }
inline InputAdapter* GetUnk304() ALWAYS_INLINE;
inline InputAdapter* GetUnk304() { return Singleton<InputAdapter>::s_instance; }
inline Object300* GetUnk300() ALWAYS_INLINE;
inline Object300* GetUnk300() { return Singleton<Object300>::s_instance; }
inline InputManager* GetInput() ALWAYS_INLINE;
inline InputManager* GetInput() { return Singleton<InputManager>::s_instance; }
inline Object2F8* GetUnk2F8() ALWAYS_INLINE;
inline Object2F8* GetUnk2F8() { return Singleton<Object2F8>::s_instance; }
inline Object2F4* GetUnk2F4() ALWAYS_INLINE;
inline Object2F4* GetUnk2F4() { return Singleton<Object2F4>::s_instance; }
inline VideoManager* GetVideos() ALWAYS_INLINE;
inline VideoManager* GetVideos() { return Singleton<VideoManager>::s_instance; }
inline Object2EC* GetUnk2EC() ALWAYS_INLINE;
inline Object2EC* GetUnk2EC() { return Singleton<Object2EC>::s_instance; }
inline Object2E8* GetUnk2E8() ALWAYS_INLINE;
inline Object2E8* GetUnk2E8() { return Singleton<Object2E8>::s_instance; }
inline Object2E4* GetUnk2E4() ALWAYS_INLINE;
inline Object2E4* GetUnk2E4() { return Singleton<Object2E4>::s_instance; }
inline Object2E0* GetUnk2E0() ALWAYS_INLINE;
inline Object2E0* GetUnk2E0() { return Singleton<Object2E0>::s_instance; }
inline Object2DC* GetUnk2DC() ALWAYS_INLINE;
inline Object2DC* GetUnk2DC() { return Singleton<Object2DC>::s_instance; }
inline Object2D8* GetUnk2D8() ALWAYS_INLINE;
inline Object2D8* GetUnk2D8() { return Singleton<Object2D8>::s_instance; }
inline FileCache* GetFileCache() ALWAYS_INLINE;
inline FileCache* GetFileCache() { return Singleton<FileCache>::s_instance; }

template <class T>
void CreateSingleton()
{
    new (MemoryId_Default) T();
}

template <class T>
void DestroySingleton()
{
    if (Singleton<T>::Exists())
        delete Singleton<T>::s_instance;
}

// How the picture is recorded to files
struct CaptureConfig {
    void Init(const CommandArgs& args);
    f32 GetFrameTime() const { f32 framesPerSecond = m_framesPerSecond;
        return 1.0f / framesPerSecond; }

    bool m_enabled;
    f32 m_framesPerSecond;
};

struct Config {
    u32 m_width;
    u32 m_height;
    u32 m_fullscreen;
    s32 m_unkC;
    s32 m_unk10;
    u8 m_unk14[0x18];
    u32 m_unk2C;
    u8 m_unk30[0x34];
    String8 m_title;
    u8 m_unk70[0xC];
    u32 m_dataVersion;
    bbool m_noWarnings;
    CaptureConfig m_capture;
    u8 m_unk8C[0x28];
    bbool m_unkB4;
    u8 m_unkB8[0xC];
    u32 m_unkC4;
    bbool m_waitVbl;
    bbool m_unkCC;
    u8 m_unkD0[4];
    bbool m_trc;
    u8 m_unkD8[4];
    bbool m_save;
    bbool m_rewards;
    bbool m_logos;
    u8 m_unkE8[8];
    bbool m_editor;
    u32 m_assertMode;
    bbool m_noGraphics;
    u8 m_unkFC[4];
    bbool m_remote;
    u8 m_unk104[4];
    bbool m_silent;
    String8 m_root;
    String8 m_map;
    s32 m_language;
    bbool m_reopenLastScene;
    bbool m_simulateCrash;
    u16 m_port;
    bbool m_disableUndo;
    bbool m_disableAutoFocus;
    bbool m_disableScheduler;
    bbool m_disableStats;
    String8 m_shadersFolder;
    f32 m_framesPerSecond;
    bbool m_scheduler;
    bbool m_noSound;
    u8 m_unk15C[4];
    bbool m_noDamage;
    u8 m_unk164[0xC];
    bbool m_hiddenAtBoot;
    bbool m_soundFree;
    bbool m_inputFocus;
    u8 m_unk17C[0x30];
    String8 m_onlineSession;
    u32 m_onlineMode;
    u32 m_onlineDebug;
    u8 m_unk1C0[0x18];
    bbool m_enableDS;
    String8 m_filterPlatform;  // the scenes leave out what isn't for this one
    u8 m_unk1E8[0x38];
    String8 m_gameLog;
    String8 m_appPath;
};

class Writer;

// The planes around the space that a camera sees
struct Frustum {
    static const s32 c_planeCount = 5;

    Plane m_planes[c_planeCount];  // left, right, top, bottom and near
};

class Camera {
public:
    void SetPosition(const Vec3& x);
    void SetDirection(const Vec3& x);
    void SetUp(const Vec3& x);
    void SetUnkE0(f32 x);
    void Apply();
    Vec3 GetPosition() const { return Vec3(m_position.m_x, m_position.m_y, m_position.m_z); }

    // Whether a part of the box may be in the picture
    bbool IsVisible(const Box& box) const
    {
        const Plane* plane = m_frustum.m_planes;
        for (s32 i = 0; i < Frustum::c_planeCount; ++i, ++plane)
        {
            if (Dot(plane->GetNearest(box), plane->GetNormal()) > plane->GetDistance())
                return 0;
        }
        return 1;
    }


    void SetUnk8(f32 x)
    {
        m_unk8 = x;
        m_unkC = 0.0f == m_unk8 ? 0.0f : 1.0f / m_unk8;
    }

    f32 m_unk0;
    f32 m_unk4;
    f32 m_unk8;
    f32 m_unkC;  // 1 / m_unk8
    u8 m_unk10[0x9C];
    Vec3 m_position;
    u8 m_unkB8[4];
    f32 m_fieldOfView;
    f32 m_aspectRatio;
    u8 m_unkC4[0x1C];
    f32 m_unkE0;
    u32 m_unkE4;
    Frustum m_frustum;  // the sides of what can be seen
    Frustum m_wideFrustum;  // the same, with some space around it
    Frustum m_unk188;
    f32 m_wideMargin;
    f32 m_unk1DC;
};

// Where the surface is that everything is reflected on. The names are guesses
struct Reflection {
    Reflection() : m_unk8(0), m_unkC(0), m_unk10(0), m_unk14(0) {}

    f32 m_height;
    f32 m_depth;
    u32 m_unk8;
    u32 m_unkC;
    u32 m_unk10;
    u32 m_unk14;
    u32 m_frame;  // when it was set
};

class View {
public:
    void SetViewport(f32 near, f32 far, u32 x, u32 y, u32 width, u32 height);
    void SetWorld(u32 x) { m_world = x; }
    void SetReflection(const Reflection& x) { m_reflection = x; }
    Camera* GetCamera() { return m_camera; }
    const Aabb& GetArea() const;
    bbool IsType(s32 x) const { return m_type == x; }
    void UpdatePixelSize()
    {
        f32 width = m_width, targetWidth = m_reflection.m_unk10;
        m_pixelWidth = 1.0f / (width == targetWidth ? width : targetWidth);
        f32 height = m_height, targetHeight = m_reflection.m_unk14;
        m_pixelHeight = 1.0f / (height == targetHeight ? height : targetHeight);
    }
    bbool Unk2E3038();
    void Update();
    void MakeCurrent();

    u8 m_unk0[4];
    Camera* m_camera;
    u8 m_unk8[4];
    bbool m_enabled;
    u8 m_unk10[0x64];
    s32 m_type;
    u8 m_unk78[0xC];
    u32 m_mask;  // one bit
    u32 m_unk88;
    Aabb m_area;
    u32 m_width;
    u32 m_height;
    f32 m_pixelWidth;
    f32 m_pixelHeight;
    u8 m_unkAC[0x10];
    u32 m_world;  // -1 if there is nothing to draw
    Reflection m_reflection;
    s32 m_capture;
    bbool m_visible;

    static View* s_main;
    static View* s_remote;
    static View* s_current;
    static Vector<View*>& GetViews(s32 i) { return s_views[i]; }

    static Vector<View*> s_views[2];
};

// The bits of all these
u32 GetViewMask(const Vector<View*>& views);

class ObjectReference;

class InputAdapter {
public:
    virtual void Unk08() = 0;
    virtual bbool Init(u32 unk) = 0;
};

class FileServer {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual bbool Mount(const Path& path, u32 unk1, u32 unk2, u32 unk3) = 0;
    virtual void Unmount(const Path& path) = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual Path Unk20(const Path& path) = 0;
    virtual void Unk24() = 0;
    virtual bbool Exists(const Path& path) = 0;
    virtual void Unk2C() = 0;
    virtual BaseFile* Open(const Path& path, u32 mode) = 0;
    // Files on the internet. They set the error if they return nothing
    virtual OnlineFile* OpenOnline(const String8& url, u32 mode, bbool* stop, FileError* error) = 0;
    virtual DownloadFile* Download(const String8& url, u32 mode, bbool* stop, FileError* error, u32 unk) = 0;
    virtual void Close(BaseFile* file) = 0;
    virtual void Unk40() = 0;
    virtual void Unk44() = 0;
    virtual void Unk48() = 0;
    virtual void Unk4C() = 0;
    virtual void Unk50() = 0;
    virtual void Unk54() = 0;
    virtual void Unk58() = 0;
    virtual void Unk5C() = 0;
    virtual void Unk60() = 0;
    virtual void Unk64() {}
    virtual void Unk68() = 0;
    virtual void Unk6C() = 0;
    virtual void Unk70() = 0;
    virtual void Unk74() = 0;
    virtual void Unk78() = 0;
    virtual void Unk7C() = 0;
    virtual void Unk80() = 0;
    virtual void Unk84() = 0;
};

// Knows where the files of the game are
class FileManager : public Singleton<FileManager> {
public:
    FileManager();
    virtual ~FileManager();

    bbool HasUnk4C() const { return m_unk4C; }
    void SetApplication(class ApplicationFramework* x) { m_unk48 = x; }
    Path MakePath(const String8& path);
    String8 MakeName(const Path& path);
    Path Resolve(const Path& path, bbool unk);
    Path Resolve(const Path& path, const u32& platform, bbool unk);
    Path ResolveCache(const Path& path);
    void SetRoot(const String8& root);
    void SetPlatform(const u32& platform);

private:
    bbool GetCookedDirectory(Path& to, const Path& path);
    bbool GetCookedDirectory(Path& to, const Path& path, const u32& platform);
    String8 GetCookedName(const String8& name, bbool unk, const u32& platform, const String8& extension);

    u32 m_unk4;
    String8 m_root;
    Path m_cooked;
    Path m_cache;
    u32 m_platform;
    void* m_unk48;
    bbool m_unk4C;
};

class ObjectReference;
class SharedTemplate;

class ResourceManager : public Mutex {
public:
    void EnableUnk1() { m_unk18_1 = 1; }
    void EnableUnk0() { m_unk18_0 = 1; }
    void SetUnk44(bbool x) { m_unk44 = x; }
    void Update(bbool unk);

    // The template that is in the file. See ResourceManager.h
    template <class T>
    T* GetTemplate(Path& path, const ObjectReference& user);
    template <class T>
    T* LoadTemplate(Path& path);
    template <class T>
    void ReadBlock(const Path& path, T*& x);
    template <class T>
    void ReadBinary(const Path& path, T*& x);
    template <class T>
    void MakeBlock(const Path& path, T*& x);
    template <class T>
    void MakeEmpty(const Path& path, T*& x);
    void OnTemplateUsed(u32 id) NEVER_INLINE;
    void ReleaseTemplate(const Path& path, const ObjectReference& user);
    void InitTemplate(SharedTemplate* x);

    u32 m_unk18_0 : 1;
    u32 m_unk18_1 : 1;
    u32 m_unk18_2 : 30;
    Map<u32, SharedTemplate*> m_templates;
    u8 m_unk34[0x10];
    bbool m_unk44;
};

class World23 {
public:
    World23();

    u8 m_unk0[0x420];
};

class Scheduler {
public:
    Scheduler();
    bbool IsStopped(u32 i) const;
    void Start(u32 i);
    void Stop(u32 i);
    void Update(u32 i, f32 time);

    u8 m_unk0[0xF0];
};

class FeedbackFXManager;

class UITextManager;

class ContextIconsManager;

class ObjectB4 {
public:
    void Shutdown();
};

class ObjectB8 {
public:
    virtual void Unk08() = 0;
    virtual void Update() = 0;
    virtual void Unk10(u32 unk1, u32 unk2, u32 unk3, u32 unk4, u32 unk5) = 0;
};

class ObjectBig {
public:
    ObjectBig();

    u8 m_unk0[0x5C0];
};

class Localisation {
public:
    void SetLanguage(s32 language, bbool unk);
};

class OnlineManager {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Update() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
};

class SaveManager {
public:
    virtual ~SaveManager();
    virtual void Init()
    {
        m_entries.resize(1);
        m_unk24 = 1;
    }
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
    virtual void Update() = 0;

    void SetUnk28(bbool x) { m_unk28 = x; }

private:
    struct Entry {
        Entry();

        u32 m_unk0;
        u32 m_unk4;
        String8 m_name;
        String8 m_value;
        u32 m_unk20;
        u32 m_unk24;
        u32 m_unk28;
    };

    Vector<Entry> m_entries;
    u8 m_unk10[0x14];
    bbool m_unk24;
    bbool m_unk28;
};

// The strings' constructor is called here, not inlined
#pragma push
#pragma dont_inline on
inline SaveManager::Entry::Entry() : m_unk0(0), m_unk4(0), m_unk20(0), m_unk24(0), m_unk28(0) {}
#pragma pop

class Object3C {
public:
    Object3C();

    u8 m_unk0[0x178];
};

class Object40 {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual void Unk10() = 0;
    virtual void Shutdown() = 0;
    virtual void Update(bbool unk) = 0;
};

class Object44 {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
};

class Object48 {
public:
    void Init();
    void Shutdown();
    void Update();
};

class ObjectF4 {
public:
    void Init();
    Path Unk241AA4(const Path& path);
};

class Pickable;

class ObjectStates;

class GameManager80 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void Update(f32 time) = 0;
    virtual void Unk1C(f32 time) = 0;
    virtual void Unk20() = 0;
    virtual void Unk24(f32 time) = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;

    ObjectFactory m_componentFactory;
    u8 m_unk34[0x60 - sizeof(ObjectFactory)];
    ObjectFactory m_treeTemplateFactory;
    ObjectFactory m_treeFactory;
    u8 m_unkC4[0x150 - 0x90 - sizeof(ObjectFactory)];
    ObjectFactory m_componentTemplateFactory;
    u8 m_unk154[0xF0 - sizeof(ObjectFactory)];
    ObjectFactory m_tree3DTemplateFactory;
    ObjectFactory m_tree3DFactory;
    u8 m_unk2A4[0x1B0 - sizeof(ObjectFactory)];
    ObjectFactory m_clipFactory;
    ObjectFactory m_trackFactory;
    ObjectFactory m_tapeFactory484;
    u8 m_unk4B4[0x90 - sizeof(ObjectFactory)];
    ObjectFactory m_inputActionFactory;
    ObjectFactory m_factory;
};

class GameManager : public InputListener {
public:
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Init(const CommandArgs& args) = 0;
    virtual void Update(f32 time) = 0;

    void SetNoDamage(bbool x) { m_noDamage = x; }
    bbool IsPaused() const { return m_unk10 && !m_unk14; }
    bbool GetUnk14() const;
    void ClearUnk14() { m_unk14 = 0; }
    f32 GetTimeScale() const { return m_timeScale; }

    u8 m_unk4[8];
    f32 m_timeScale;
    bbool m_unk10;
    bbool m_unk14;
    u8 m_unk18[0x14];
    bbool m_noDamage;
};

class Service24 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Update() = 0;
};

class Service34 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Update() = 0;
};

class Service28 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Update() = 0;
};

class ServiceC {
public:
    virtual void Unk08() = 0;
    virtual void Update() = 0;
};

class Service18 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Update() = 0;
};

class Services {
public:
    Service24* GetUnk2C() { return m_unk2C; }
    Service24* GetUnk28() { return m_unk28; }
    Service34* GetUnk4() { return m_unk4; }
    Service28* GetUnk30() { return m_unk30; }
    ServiceC* GetUnkC() { return m_unkC; }
    Service18* GetUnk10();

    u8 m_unk0[4];
    Service34* m_unk4;
    u8 m_unk8[4];
    ServiceC* m_unkC;
    Service18* m_unk10;
    u8 m_unk14[0x14];
    Service24* m_unk28;
    Service24* m_unk2C;
    Service28* m_unk30;
};

class ObjectE4 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
    virtual void Unk38() = 0;
    virtual void Update(f32 time) = 0;
};

class ObjectE8 {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual void Update(f32 time) = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Shutdown() = 0;
};

class InputManager {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Update(f32 time) = 0;
    virtual void Init() = 0;
    virtual void Shutdown() = 0;

    bbool IsUnk44() const { return m_unk44; }
    bbool HasUnk40() const { return m_unk40 != 0; }

    u8 m_unk4[0x3C];
    u32 m_unk40;
    bbool m_unk44;
};

class Object870 {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Update(f32 time) = 0;
    virtual void Draw() = 0;
    virtual void Unk3C() = 0;
    virtual void Unk40() = 0;
    virtual void Unk44() = 0;
    virtual void Unk48() = 0;
    virtual void Unk4C() = 0;
    virtual void Unk50() = 0;
    virtual void Unk54() = 0;
    virtual void Unk58() = 0;
    virtual void Unk5C() = 0;
    virtual void Unk60() = 0;
    virtual void Unk64() = 0;
    virtual void Unk68() = 0;
    virtual void Unk6C() = 0;
    virtual void Unk70() = 0;
    virtual void Unk74() = 0;
    virtual void Unk78() = 0;
    virtual void Unk7C() = 0;
    virtual void Unk80() = 0;
    virtual void Unk84() = 0;
    virtual void Unk88() = 0;
    virtual void Unk8C() = 0;
    virtual void Unk90() = 0;
    virtual void Unk94() = 0;
    virtual void Unk98() = 0;
    virtual World* GetWorld() = 0;
    virtual void UnkA0() = 0;
    virtual void UnkA4() = 0;
    virtual Actor* FindActor(const String8& name) = 0;

    void Unk651A2C();
    void OnWorldActivated(World* world);
    void OnWorldDeactivated(World* world);
    s32 GetUnk654268() const;

    // Has files that all games need. The name is a guess
    struct Files {
        u8 m_unk0[0x90];
        Path m_cameraShake;
    };

    u8 m_unk4[8];
    bbool m_unkC;
    u8 m_unk10[0xAC];
    bbool m_unkBC;
    u8 m_unkC0[0x20];
    Files* m_unkE0;
};

// 2C2DC
class Object2DC : public Singleton<Object2DC> {
public:
    Object2DC();
    ~Object2DC() {}

    void Unk23E470(bbool unk);
    void InitUnk28() { m_unk28.Init(); }

    struct Unk4 {
        ~Unk4();
        u8 m_unk0[0x24];
    } m_unk4;
    struct Unk28 {
        ~Unk28();
        void Init();
        u8 m_unk0[0x4C];
    } m_unk28;
};

class Object2D8 {
public:
    void Init();
    void Update();
};

class Object2E0 {
public:
    void Update(f32 time);
};

class Object2E4 {
public:
    void Update(f32 time);
};

class Object2E8 {
public:
    void Unk2F80D8();
    void Shutdown(bbool unk);
};

class Path;
class TextureAtlas;

class Object2EC {
public:
    void Init();
    TextureAtlas* GetAtlas(const Path& path);
};

class Object2F4 {
public:
    void Init();
    void Update();
};

class Object2F8 {
public:
    void Shutdown();
};

class Object300 {
public:
    // Finds the files that belong to names
    class Paths {
    public:
        Path& Find(const String8& name);
    };

    void Init();

    u8 m_unk0[4];
    Paths m_paths;
};

// Most names are guesses
// The categories of sounds. The names are guesses
class SoundCategories {
public:
    // Its index, or -1
    s32 Find(StringId name) const;
};

class Beat;
class Brick;
class TapeBeat;

// What is heard of a set of music
struct MusicPosition;

// Plays the music of songs. The names are guesses
class MusicTrackPlayers {
public:
    // Returns the number of the sound
    u32 Open(u32 set, const MusicTrackData* data, TapeBeat tapeStart, Beat start, Beat end, u32 unk,
             Brick* brick, const String8& category, f32 unk2);
    u32 IsReady(u32 sound);
    void Stop(u32 sound);
    bbool IsDone(u32 sound);
    // The others are for all sounds of a set
    void Reset(u32 set);
    void Seek(u32 set, Beat beat);
    void StartSet(u32 set);
    void PauseSet(u32 set);
    bbool IsSetPlaying(u32 set);
    const MusicPosition& GetPosition(u32 set) const;
    const MusicPosition& GetCurrentPosition() const;
    f32 GetTime(u32 set, Beat beat) const;
    void Remove(u32 sound);
    // Stops the sounds of a clip
    void RemoveClip(Brick* brick);
    // Clips that have to know the beat of the set
    void Add(u32 set, SoundSetClipPlayer* clip);
    void Remove(u32 set, SoundSetClipPlayer* clip);
};

class SoundManager {
public:
    void Init();
    void Update();
    void SetVolume(f32 decibels);
    void SetMusicVolume(u32 music, f32 volume);
    // The sounds are ready, but silent until they are started
    SoundHandle Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 unk2);
    SoundHandle PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk);
    void Start(SoundHandle sound);
    void Start(SoundHandle sound, const SoundStart& start);
    void Stop(SoundHandle sound);
    void Cancel(SoundHandle sound);
    void SetPosition(SoundHandle sound, const Vec3& x);
    bbool IsPlaying(SoundHandle sound);
    bbool IsPaused(SoundHandle sound);
    bbool GetUnkA4(SoundHandle sound);
    // One with this descriptor that is played already
    SoundHandle Find(const SoundDescriptor_Template* descriptor);
    // The music with this id, or NULL
    Music* GetMusic(u32 id);
    void AddMusic(Music* x);
    void RemoveMusic(Music* x);

    u8 m_unk0[0xC];
    ObjectFactory m_modifierFactory;
    u8 m_unk0C[0x80 - sizeof(ObjectFactory)];
    SoundCategories* m_categories;
    MusicTrackPlayers* m_trackPlayers;
    SoundPlayers* m_players;
    u8 m_unk98[0x34];
    bbool m_isReady;
};

struct AnimationMeshData;
class AnimMeshVertex;
struct AnimMeshVertexInstance;
struct AnimMeshVertexSettings;
class Material;
struct Transform2;

class Object30C {
public:
    // An animation whose bones are updated by another thread
    struct Animation {
        Animation(const ObjectReference& actor, AnimationMeshData* data) : m_unk0(0), m_actor(actor), m_data(data) {}

        u32 m_unk0;
        ObjectReference m_actor;
        AnimationMeshData* m_data;
    };

    void Update();
    void Unk1F9478(bbool unk);
    void Unk1F9330(View* view);
    void Unk1F93D8(View* view);
    // Gives the index of the material, which is added if it is new
    u32 AddMaterial(const Material& material);
    void DrawInstances(const AnimMeshVertex* data, const Vector<AnimMeshVertexInstance>& instances, const AnimMeshVertexSettings& settings,
                       const Transform2& transform, f32 unk1, bbool unk2);
    void DrawInstances(const AnimMeshVertex* data, VectorBase<AnimMeshVertexInstance>::Iterator first,
                       VectorBase<AnimMeshVertexInstance>::Iterator last, const AnimMeshVertexSettings& settings, const Transform2& transform, f32 unk1,
                       bbool unk2);
    void AddAnimation(const ObjectReference& actor, AnimationMeshData* data) { m_animations.Add(Animation(actor, data)); }

    u8 m_unk0[0x50];
    SmallVector<Animation, 1, 5> m_animations;
};

class Object314 {
public:
    // Nothing if it isn't loaded
    TextureReference Find(const ResourceKey& key, u32 type);
    // Loads it, or adds a user
    Texture* Acquire(u32 type, const ResourceKey& key);
    void Release(Texture* texture);
    TextureReference GetReference(u32 type, const ResourceKey& key);
    void ReleaseReference(TextureReference x);
    void StartLoading(TextureReference x);
    void StopLoading(TextureReference x);
    void Init();
    void InitUnk3BC() { m_unk3BC.Init(); }
    void Unk3BCShutdown(bbool unk) { m_unk3BC.Shutdown(unk); }
    void Update();

    u8 m_unk0[0x3BC];
    struct Unk3BC {
        void Init();
        void Shutdown(bbool unk);
        u32 m_unk0;
    } m_unk3BC;
};

class Object324 {
public:
    void SetUnk4(bbool x) { m_unk4 = x; }

    u8 m_unk0[4];
    bbool m_unk4;
};

// Objects are updated and drawn after the ones that their cells are in
class Cell {
public:
    void SetUnk8(u32 x) { m_unk8 = x; }
    static const u32 c_allViews = 0xFFFFFFFF;

    // The views that show the object, one bit for each
    u32 GetViews() const { return m_views; }
    void SetViews(u32 x)
    {
        if (m_views != x)
        {
            m_views = x;
            m_unk4 = 0;
        }
    }
    Cell* GetParent() const { return m_parent; }

private:
    u32 m_views;
    u32 m_unk4;
    u32 m_unk8;
    u8 m_unkC[0xC];
    Cell* m_parent;
};

class Scene;

class CellTree {
public:
    void Attach(Cell* parent, Cell* child);
    void Detach(Cell* parent, Cell* child);
    Vector<View*>& GetViews(u32 i);
};

class Object328 {
public:
    CellTree& GetCells() { return m_cells; }
    const SmallVector<World*, 1, 5>& GetWorlds() const { return m_worlds; }

    void Remove(Pickable* object, bbool unk);
    // For the objects of the scenes. The names are guesses
    void Register(Pickable* object);
    void Unregister(Pickable* object);
    void RemoveScene(Scene* scene);
    // Returns NULL if it is not possible
    Actor* Spawn(const SpawnInfoReference& info);
    void Init();
    void BeginFrame();
    void Update(f32 time);
    void EndFrame();
    void Draw();
    void Unk34121C();
    void Unk34351C();
    void Unk3437F4();
    bbool HasRequests() const;
    // For the thread that loads them
    void OnWorldLoaded(World* world);
    void OnActorLoaded(const SpawnInfoReference& info);
    void OnTaskDone(LoadTask* task);

private:
    u8 m_unk0[4];
    SmallVector<World*, 1, 5> m_worlds;
    u8 m_unk18[0x120 - 0x18];
    CellTree m_cells;
};

// Everything the engine's parts share
struct Engine {
    void SetWorld54(World23* x) { m_unk54 = x; }
    void SetScheduler(Scheduler* x) { m_scheduler = x; }
    void SetFeedbackFX(FeedbackFXManager* x) { m_feedbackFX = x; }
    void SetBig(ObjectBig* x);
    void Update();
    void Init();
    void Unk34A5C0();
    void Unk348A60();

    u8 m_unk0[0x24];
    OnlineManager* m_online;
    CameraFeed* m_camera;
    u8 m_unk2C[0xC];
    SaveManager* m_save;
    Object3C* m_unk3C;
    Object40* m_unk40;
    Object44* m_unk44;
    Object48* m_unk48;
    Object44* m_unk4C;
    u8 m_unk50[4];
    World23* m_unk54;
    u8 m_unk58[0xC];
    EventSender* m_events;
    u8 m_unk68[0x14];
    Config* m_config;
    GameManager80* m_unk80;
    ObjectStates* m_states;
    u8 m_unk88[4];
    ResourceManager* m_resources;
    u8 m_unk90[8];
    GameManager* m_game;
    Scheduler* m_scheduler;
    u8 m_unkA0[4];
    ObjectFactory* m_actorFactory;
    FeedbackFXManager* m_feedbackFX;
    UITextManager* m_textManager;
    ContextIconsManager* m_contextIcons;
    ObjectB4* m_unkB4;
    ObjectB8* m_unkB8;
    u8 m_unkBC[0x14];
    Localisation* m_localisation;
    u8 m_unkD4[0xC];
    Services* m_services;
    ObjectE4* m_unkE4;
    ObjectE8* m_unkE8;
    u8 m_unkEC[8];
    ObjectF4* m_unkF4;
    f32 m_time;
    u8 m_unkFC[0xC];
    f32 m_frameTime;
    bbool m_initialized;
    u32 m_frame;
    SystemTime m_systemTime;
};

extern Engine g_engine;

extern Object870* g_unkD870;

inline Object870* GetUnkD870() ALWAYS_INLINE;
inline Object870* GetUnkD870() { return g_unkD870; }
inline Config* GetConfig() ALWAYS_INLINE;
inline Config* GetConfig() { return g_engine.m_config; }
inline View* GetMainView() ALWAYS_INLINE;
inline View* GetMainView() { return View::s_main; }
inline View* GetRemoteView() ALWAYS_INLINE;
inline View* GetRemoteView() { return View::s_remote; }

// Which parts write to the log
class LogFilter {
public:
    static void Create();
    static LogFilter* Get();
    void Add(const String8& name, u32 platforms);
};

inline void Sleep(u32 milliseconds)
{
    OSSleepTicks(OSMillisecondsToTicks((OSTime)milliseconds));
}

class Assert {
public:
    static void AddMode(u32 mode) { s_mode |= mode; }

    static u32 s_mode;
};

}  // namespace engine

#endif  // ENGINE_ENGINE_H

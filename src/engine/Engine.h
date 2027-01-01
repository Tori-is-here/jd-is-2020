#ifndef ENGINE_ENGINE_H
#define ENGINE_ENGINE_H

#include "Aabb.h"
#include "CameraFeed.h"
#include "Color.h"
#include "CommandArgs.h"
#include "FileListLoader.h"
#include "GameEvent.h"
#include "SmallVector.h"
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
class SoundAdapter;
class InputManager;
class FileCache;
class ThreadManager;
class InstallManager;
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
class Resources;
struct ResourceKey;
class Object324;
class WorldManager;
class SpawnInfoReference;
class HandleTable;
class SoundManager;
class LoadTask;
class SoundSetClipPlayer;
class InputEvents;
class BaseSoundInstance;
class SoundBus;
class SoundReadThread;
class ReverbSettings;
class SoundComponent;
struct SoundDescriptor_Template;
class SoundManager;
class Clip;
class ClipPlayer;
class TapePlayer;
class MusicTrackData;
class MusicTrackPlayers;
class SoundPlayers;
class SoundSystem;
class Texture;
class Music;

inline InputEvents* GetInputEvents() ALWAYS_INLINE;
inline InputEvents* GetInputEvents() { return Singleton<InputEvents>::s_instance; }
inline WorldManager* GetWorldManager() ALWAYS_INLINE;
inline WorldManager* GetWorldManager() { return Singleton<WorldManager>::s_instance; }
inline Object324* GetUnk324() ALWAYS_INLINE;
inline Object324* GetUnk324() { return Singleton<Object324>::s_instance; }
inline FileManager* GetFiles() ALWAYS_INLINE;
inline FileManager* GetFiles() { return Singleton<FileManager>::s_instance; }
inline FileServer* GetFileServer() ALWAYS_INLINE;
inline FileServer* GetFileServer() { return Singleton<FileServer>::s_instance; }
inline GfxAdapter* GetGfx() ALWAYS_INLINE;
inline GfxAdapter* GetGfx() { return Singleton<GfxAdapter>::s_instance; }
inline Resources* GetResources() ALWAYS_INLINE;
inline Resources* GetResources() { return Singleton<Resources>::s_instance; }
inline ThreadManager* GetThreadManager() ALWAYS_INLINE;
inline ThreadManager* GetThreadManager() { return Singleton<ThreadManager>::s_instance; }
inline Object30C* GetUnk30C() ALWAYS_INLINE;
inline Object30C* GetUnk30C() { return Singleton<Object30C>::s_instance; }
inline SoundManager* GetSound() ALWAYS_INLINE;
inline SoundManager* GetSound() { return Singleton<SoundManager>::s_instance; }
inline SoundAdapter* GetSoundAdapter() ALWAYS_INLINE;
inline SoundAdapter* GetSoundAdapter() { return Singleton<SoundAdapter>::s_instance; }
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
inline InstallManager* GetInstallManager() ALWAYS_INLINE;
inline InstallManager* GetInstallManager() { return Singleton<InstallManager>::s_instance; }
inline FileCache* GetFileCache() ALWAYS_INLINE;
inline FileCache* GetFileCache() { return Singleton<FileCache>::s_instance; }

}  // namespace engine

// After the functions above, which set the order of the instances
#include "EngineParts.h"
#include "Resources.h"
#include "ThreadManager.h"

namespace engine {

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

    CaptureConfig();

    bool m_enabled;
    f32 m_framesPerSecond;
    Path m_path;
    u8 m_unk20[0x10];
    bbool m_unk30;
    u8 m_unk34[8];
};

struct Config {
    struct NamedPath {
        Path m_path;
        u32 m_unk18;
    };
    struct PathSet {
        Path m_unk0;
        Path m_unk18;
        Path m_unk30;
    };

    Config()
        : m_width(0x430), m_height(0x25B), m_fullscreen(0), m_unkC(0), m_unk10(0), m_unk2C(0), m_unk30(0.0f),
          m_unk34(0.0f), m_unk38(10.0f), m_unk3C(1), m_unk70(0), m_unk74(0), m_unk78(1), m_dataVersion(0),
          m_noWarnings(0), m_unkC0(0), m_unkC4(0), m_waitVbl(1), m_unkCC(0), m_unkD0(0), m_trc(1), m_unkD8(0),
          m_save(1), m_rewards(1), m_logos(1), m_unkE8(0), m_unkEC(0), m_editor(1), m_assertMode(-1),
          m_noGraphics(0), m_unkFC(0), m_remote(0), m_unk104(0), m_silent(0), m_root(""), m_map(""),
          m_language(-1), m_reopenLastScene(0), m_simulateCrash(0), m_port(1001), m_disableUndo(0),
          m_disableAutoFocus(0), m_disableScheduler(0), m_disableStats(0), m_shadersFolder(""),
          m_framesPerSecond(0.0f), m_scheduler(0), m_noSound(0), m_unk15C(0), m_noDamage(0), m_unk164(0),
          m_unk168(1), m_unk16C(1), m_hiddenAtBoot(0), m_soundFree(1), m_inputFocus(0), m_unk17C(0),
          m_unk180(0), m_unk184(""), m_unk190(""), m_unk19C(""), m_unk1A8(0), m_onlineSession(""),
          m_onlineMode(0), m_onlineDebug(0), m_unk1C0(0), m_unk1C4(0), m_unk1C8(""), m_unk1D4(0),
          m_enableDS(0), m_unk1E8(-1)
    {
        m_unk14 = 0.1f;
        m_unk18 = 0.2f;
        m_unk1C = 0.4f;
    }
    ~Config() {}

    u32 m_width;
    u32 m_height;
    u32 m_fullscreen;
    s32 m_unkC;
    s32 m_unk10;
    f32 m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
    String8 m_unk20;
    u32 m_unk2C;
    f32 m_unk30;
    f32 m_unk34;
    f32 m_unk38;
    bbool m_unk3C;
    Path m_unk40;
    String8 m_unk58;
    String8 m_title;
    u32 m_unk70;
    u32 m_unk74;
    bbool m_unk78;
    u32 m_dataVersion;
    bbool m_noWarnings;
    CaptureConfig m_capture;
    u32 m_unkC0;
    u32 m_unkC4;
    bbool m_waitVbl;
    bbool m_unkCC;
    u32 m_unkD0;
    bbool m_trc;
    u32 m_unkD8;
    bbool m_save;
    bbool m_rewards;
    bbool m_logos;
    u32 m_unkE8;
    u32 m_unkEC;
    bbool m_editor;
    u32 m_assertMode;
    bbool m_noGraphics;
    u32 m_unkFC;
    bbool m_remote;
    u32 m_unk104;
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
    u32 m_unk15C;
    bbool m_noDamage;
    u32 m_unk164;
    bbool m_unk168;
    bool m_unk16C;
    bbool m_hiddenAtBoot;
    bbool m_soundFree;
    bbool m_inputFocus;
    u32 m_unk17C;
    u32 m_unk180;
    String8 m_unk184;
    String8 m_unk190;
    String8 m_unk19C;
    u32 m_unk1A8;
    String8 m_onlineSession;
    u32 m_onlineMode;
    u32 m_onlineDebug;
    u32 m_unk1C0;
    u32 m_unk1C4;
    String8 m_unk1C8;
    u32 m_unk1D4;
    bbool m_enableDS;
    String8 m_filterPlatform;  // the scenes leave out what isn't for this one
    s32 m_unk1E8;
    u32 m_unk1EC;
    Vector<NamedPath> m_unk1F0;
    Vector<PathSet> m_unk1FC;
    Path m_unk208;
    String8 m_gameLog;
    String8 m_appPath;
};

class Writer;

// The planes around the space that a camera sees
struct Frustum {
    enum {
        Plane_Left,
        Plane_Right,
        Plane_Top,
        Plane_Bottom,
        Plane_Near
    };
    static const s32 c_planeCount = 5;

    void Set(const Vec3& position, const Vec3& direction, const Vec3& up, f32 fieldOfView, f32 aspectRatio, f32 nearDistance);
    // Whether a part of the box may be inside
    bbool IsVisible(const Box& box) const
    {
        const Plane* plane = m_planes;
        for (s32 i = 0; i < c_planeCount; ++i, ++plane)
        {
            if (Dot(plane->GetNearest(box), plane->GetNormal()) > plane->GetDistance())
                return 0;
        }
        return 1;
    }
    bbool IsVisible(const Aabb& box, f32 depth) const { return IsVisible(Box(box, depth)); }

    Plane m_planes[c_planeCount];
};

class Camera {
public:
    Camera();
    ~Camera();

    void SetPosition(const Vec3& x);
    void SetDirection(const Vec3& x);
    void SetUp(const Vec3& x);
    void SetUnkE0(f32 x);
    // Gives the area to the graphics adapter
    void Apply();
    // Calculates everything that depends on the settings
    void Unk24F0E4();
    void UpdateTangents();
    // The corners of the picture at a depth
    void GetCorners(f32 depth, Vec2* corners) const;
    Aabb GetBounds(f32 depth) const;
    void UpdateAspectRatio();
    Vec3 GetPosition() const { return Vec3(m_position.m_x, m_position.m_y, m_position.m_z); }
    f32 GetNear() const { return m_near; }
    f32 GetFar() const { return m_far; }
    f32 GetFieldOfView() const { return m_fieldOfView; }
    f32 GetAspectRatio() const { return m_aspectRatio; }
    f32 GetWidth() const { return m_end.m_x - m_start.m_x; }
    f32 GetHeight() const { return m_end.m_y - m_start.m_y; }
    const Frustum& GetFrustum() const { return m_frustum; }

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

    enum {
        Mirror_X = 1 << 0,
        Mirror_Y = 1 << 1
    };

    f32 m_near;
    f32 m_far;
    f32 m_unk8;
    f32 m_unkC;  // 1 / m_unk8
    // The part of the screen, from 0 to 1
    Vec2 m_start;
    Vec2 m_end;
    // In the middle of each side of the picture
    Vec2 m_left;
    Vec2 m_right;
    Vec2 m_top;
    Vec2 m_bottom;
    Vec3 m_center;  // the position when the rest was calculated
    // The directions to the middle of each side. The second number is 1 / depth
    Vec2 m_leftDirection;
    Vec2 m_rightDirection;
    Vec2 m_topDirection;
    Vec2 m_bottomDirection;
    // The directions to the corners
    Vec3 m_topLeft;
    Vec3 m_topRight;
    Vec3 m_bottomLeft;
    Vec3 m_bottomRight;
    f32 m_unk9C;
    f32 m_unkA0;
    f32 m_tangentX;  // of the field of view
    f32 m_tangentY;
    Vec3 m_position;
    f32 m_unkB8;
    f32 m_fieldOfView;
    f32 m_aspectRatio;
    u32 m_unkC4;
    Vec3 m_direction;
    Vec3 m_up;
    f32 m_unkE0;
    u32 m_mirror;  // Mirror
    Frustum m_frustum;  // the sides of what can be seen
    Frustum m_wideFrustum;  // the same, with some space around it
    Frustum m_unk188;
    f32 m_wideMargin;
    f32 m_unk1DC;
};

// Where the surface is that everything is reflected on. The names are guesses
struct Reflection {
    Reflection() : m_height(0.0f), m_depth(0.0f), m_unk8(0), m_unkC(0), m_unk10(0), m_unk14(0), m_frame(0) {}

    f32 m_height;
    f32 m_depth;
    u32 m_unk8;
    u32 m_unkC;
    u32 m_unk10;
    u32 m_unk14;
    u32 m_frame;  // when it was set
};

// Where the picture of a camera is. It has the range of the depth values too
struct Viewport {
    f32 m_x;
    f32 m_y;
    f32 m_width;
    f32 m_height;
    f32 m_near;
    f32 m_far;
};

class View {
public:
    // The camera is made by Init
    View(u32 mask, u32 list);
    virtual ~View();
    virtual void SetSize(u32 width, u32 height);

    void SetViewport(f32 near, f32 far, u32 left, u32 top, u32 right, u32 bottom);
    // The part of the screen that it is drawn to, from 0 to 1
    void SetScreenArea(f32 left, f32 top, f32 right, f32 bottom);
    void SetFrustum(const Frustum& x);
    void SetEnabled(bbool x);
    void SetWorld(u32 x) { m_world = x; }
    void SetReflection(const Reflection& x) { m_reflection = x; }
    Camera* GetCamera() { return m_camera; }
    const Viewport& GetViewport() const;
    bbool IsType(s32 x) const { return m_type == x; }
    bbool Unk2E3038();
    // The view is the main one if there was none
    static View* Create(const char* name, u32 mask, u32 list, bbool main);
    static void Destroy(View* x);
    static void DeleteAll();
    void Init();
    void DeleteCamera();
    void SetMain();
    void SetRemote();
    void Update();
    void MakeCurrent();
    // Where a position is seen, in pixels, and back
    void Project(const Vec3& position, Vec3& result);
    void Unproject(const Vec3& position, Vec3& result);

    Camera* m_camera;
    u32 m_unk8;
    bbool m_enabled;
    u32 m_unk10;
    Vec2 m_unk14;
    Vec2 m_unk1C;
    Frustum m_frustum;
    s32 m_type;
    String8 m_name;
    u32 m_mask;  // one bit
    u32 m_list;
    Viewport m_viewport;
    f32 m_left;
    f32 m_top;
    f32 m_right;
    f32 m_bottom;
    f32 m_unkB4;
    f32 m_unkB8;
    u32 m_world;  // -1 if there is nothing to draw
    Reflection m_reflection;
    s32 m_capture;
    bbool m_visible;

    static View* s_main;
    static View* s_remote;
    static View* s_current;
    static Vector<View*>& GetViews(s32 i) { return s_views[i]; }

    static Vector<View*> s_views[2];

private:
    static void Remove(View* x);
};

// The bits of all these
u32 GetViewMask(const Vector<View*>& views);

class ObjectReference;

// The parts of the sound that depend on the console. The name is confirmed by
// those of the game's logs
class SoundAdapter : public Singleton<SoundAdapter> {
public:
    virtual ~SoundAdapter();
    virtual bbool Init(u32 unk) = 0;
    virtual bbool IsReady() = 0;
    virtual void Unk14() = 0;
    virtual void Update(f32 seconds) = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Shutdown() = 0;
    virtual void Stop() = 0;

    SoundReadThread* GetReadThread();
    // Changes one of the hardware's effects slowly
    void SetReverb(const ReverbSettings& settings, u32 effect, f32 time);
};

class FileServer : public Singleton<FileServer> {
public:
    virtual ~FileServer() {}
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
    const u32& GetPlatform() const { return m_platform; }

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
    ResourceManager();
    ~ResourceManager();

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

class MetronomeManager;

class FeedbackFXManager;

class UITextManager;

class ContextIconsManager;

// A file that will be read from a pack
struct PackRequest {
    PackRequest() : m_unk0(0), m_unk8(0), m_unk10(0), m_unk30(0), m_unk38(0) {}

    u32 m_unk0;
    u64 m_unk8;
    u64 m_unk10;
    Path m_path;
    u64 m_unk30;
    u32 m_unk38;
};

struct PackRequestAllocator : Allocator<PackRequest> {
    // Does nothing, but the game calls it
    const PackRequestAllocator& SetMemoryId(u32) const NEVER_INLINE { return *this; }
};

// The large files that contain the other files
class PackManager {
public:
    PackManager();
    virtual ~PackManager();

    void Shutdown();
    // Sorts them by their places on the disc
    void Sort(Vector<PackRequest*>& requests);
    BaseFile* Open(const Path& path, u32 mode);
    void Unk2ED230();
    u32 GetCount()
    {
        ScopedLock lock(&m_mutex);
        return m_packs.size();
    }

    u8 m_unk4[0x30];
    Mutex m_mutex;
    u8 m_unk4C[0x1C];
    Vector<void*> m_packs;
    u8 m_unk74[0xA4];
};

class ObjectB8 {
public:
    virtual ~ObjectB8();
    virtual void Update() = 0;
    virtual void Unk10(u32 unk1, u32 unk2, u32 unk3, u32 unk4, u32 unk5) = 0;
    virtual void Shutdown() = 0;
};

class ObjectBig {
public:
    ObjectBig();

    u8 m_unk0[0x5C0];
};

// Something that is updated in every frame
class Updatable {
public:
    virtual ~Updatable();
    virtual void Update() = 0;
};

class Localisation : public Updatable {
public:
    Localisation();
    virtual ~Localisation();
    virtual void Update();

    void SetLanguage(s32 language, bbool unk);

    u8 m_unk4[0xA4];
};

class TRCManagerAdapter {
public:
    TRCManagerAdapter();
    virtual ~TRCManagerAdapter();

    u8 m_unk4[0x174];
};

// What players made themselves, such as videos
class UserGeneratedContent {
public:
    virtual ~UserGeneratedContent();
    virtual void Init() = 0;
    virtual void Shutdown() = 0;
    virtual void Update() = 0;
};

class Pickable;

class ObjectStates;

class GameManager80 {
public:
    virtual ~GameManager80();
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
    ObjectFactory m_eventFactory;
    ObjectFactory m_treeTemplateFactory;
    ObjectFactory m_treeFactory;
    ObjectFactory m_musicTreeTemplateFactory;
    ObjectFactory m_musicTreeFactory;
    u8 m_unk124[0x30];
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
    virtual ~GameManager();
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

class ObjectE4 {
public:
    virtual ~ObjectE4();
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
    virtual void Unk9C() = 0;
    virtual void UnkA0() = 0;
    virtual void UnkA4() = 0;
    virtual void UnkA8() = 0;
    virtual void Shutdown() = 0;
};

class RedeemCodeAdapter {
public:
    virtual ~RedeemCodeAdapter();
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
    virtual void Unk34() = 0;
    virtual void Unk38() = 0;
    virtual void Unk3C() = 0;
    virtual bbool Unk40() = 0;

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

    bbool Read(u32 reader, const Path& path, BaseFile* file, Resource* resource);

    struct Unk4 {
        ~Unk4();
        u32 Open();
        void Close(u32 reader);
        // The resources whose files have been read
        void TakeDone(u32 reader, Vector<Resource*>& resources);
        void Wait(u32 reader);
        u8 m_unk0[0x24];
    } m_unk4;
    struct Unk28 {
        ~Unk28();
        void Init();
        u8 m_unk0[0x4C];
    } m_unk28;
};

class InstallManager {
public:
    InstallManager();
    virtual ~InstallManager();

    void Init();
    void Update();

    u8 m_unk4[8];
};

class Object2E0 {
public:
    void Update(f32 time);
};

class Object2E4 {
public:
    void Update(f32 time);
};

class Path;
class TextureAtlas;

class Object2EC {
public:
    Object2EC();
    virtual ~Object2EC();

    void Init();
    TextureAtlas* GetAtlas(const Path& path);

    u8 m_unk4[0x28];
};

class Object2F4 {
public:
    Object2F4();
    virtual ~Object2F4();

    void Init();
    void Update();

    u8 m_unk4[0x84];
};

class Object2F8 {
public:
    void Shutdown();
};

// Most names are guesses
class Beat;
class Brick;
class TapeBeat;

// What is heard of a set of music
struct MusicPosition;

class FadeCurves;
class SoundCategories;
class SoundInstance;

class SoundConfig_Template;
class SoundInstances;
class MusicManager;
class NamedSoundBus;
class SoundCommand;
class BusVolumeCommand;
class BusPitchCommand;
class BusFilterCommand;
class AuxReverbCommand;
class BusMixCommand;

class SoundManager : public EventListener, public Singleton<SoundManager> {
public:
    SoundManager();
    virtual ~SoundManager();
    virtual void ReceiveEvent(GameEvent* event);
    virtual String8 GetListenerName() { return "SoundManager"; }

    void StopAll();
    void Shutdown();
    void Init();
    void Update(f32 seconds);
    // Deletes all sounds
    void Clear();
    void SetVolume(f32 decibels);
    void SetMusicVolume(u32 music, f32 volume);
    // The sounds are ready, but silent until they are started
    SoundHandle Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 unk2);
    SoundHandle PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk);
    void Start(SoundHandle sound);
    bbool Start(SoundHandle sound, const SoundStart& start);
    void Stop(SoundHandle sound);
    void Cancel(SoundHandle sound);
    void SetPosition(SoundHandle sound, const Vec3& x);
    bbool IsPlaying(SoundHandle sound);
    bbool IsPaused(SoundHandle sound);
    bbool GetUnkA4(SoundHandle sound);
    // One with this descriptor that is played already
    SoundHandle Find(const SoundDescriptor_Template* descriptor);
    // How long sounds take to get silent when they are paused, in seconds
    f32 GetPauseTime() const;
    // The same for when they go on
    f32 GetResumeTime() const;
    // Called when a sound is played, and when it isn't any more
    void AddInstance(BaseSoundInstance* x);
    // Whether its categories have space for it
    bbool AddToCategories(SoundInstance* x, const ObjectReference& actor, const SoundDescriptor_Template* descriptor);
    void RemoveInstance(BaseSoundInstance* x);
    // The music doesn't wait to play it any more
    void RemoveSound(BaseSoundInstance* x);
    // Plays it with the music. These return whether it was possible
    bbool StartWithTrack(SoundHandle sound, u32 mode, u32 unk);
    bbool StartWithMusic(SoundHandle sound, u32 music, f32 unk, u32 unk2);
    // The sound or music with this handle, or NULL
    BaseSoundInstance* FindInstance(SoundHandle handle);
    SoundBus* GetBus(StringId name);
    // The music with this id, or NULL
    Music* GetMusic(u32 id);
    void AddMusic(Music* x);
    void RemoveMusic(Music* x);

    void StopMusic(f32 fadeTime);
    // Whether nothing else uses the sound
    bbool Unshare(SoundInstance* x);
    // The time is that of the settings if it is negative. The mask says who
    // wants the pause
    void Pause(f32 time, u32 mask);
    void Resume(f32 time, u32 mask);

    // The one of the settings, or NULL
    EventBusMix* GetMix(StringId name);
    void StartMix(const BusMix& mix);
    void StopMix(StringId name);
    f32 GetFadeTime(StringId name);
    void StartFade(StringId name);
    bbool IsFading(StringId name);
    void SetBusVolume(StringId name, Volume volume, f32 time);
    void SetBusFilter(StringId name, SoundBus_Template::FilterType type, f32 frequency, f32 quality, f32 time);
    void SetBusPitch(StringId name, f32 pitch);
    void SetBusEffect(StringId name, u32 effect, f32 decibels, f32 time);
    void Run(const Vector<SoundCommand*>& commands, StringId sender);

    u32 GetOutputs() const { return m_outputs; }
    SoundConfig_Template* GetSettings() const { return m_config; }

private:
    typedef Map<u32, NamedSoundBus*> Buses;

    void UpdateMixes(f32 seconds);
    bbool HasBus(StringId name) const;
    void RunVolume(const BusVolumeCommand* command);
    void RunPitch(const BusPitchCommand* command);
    void RunFilter(const BusFilterCommand* command);
    void RunReverb(const AuxReverbCommand* command);
    void RunMix(BusMixCommand* command, StringId sender);
    void StartReverb(const AuxReverbCommand* command);
    void UpdateHeadphones();
    void AddHeadphones();
    void RemoveHeadphones();

    bbool m_hasHeadphones;

public:
    ObjectFactory m_modifierFactory;
    ObjectFactory m_commandFactory;

private:
    u32 m_unk6C;  // is never set
    SmallVector<BaseSoundInstance*, 1, 5> m_playing;
    SoundInstances* m_instances;
    MusicManager* m_music;

public:
    SoundCategories* m_categories;
    MusicTrackPlayers* m_trackPlayers;
    SoundPlayers* m_players;
    SoundConfig_Template* m_config;

private:
    Buses m_buses;
    Vector<BusMix> m_mixes;  // the most important ones come first
    Vector<AuxReverbCommand> m_reverbs;

public:
    bbool m_isReady;
    u32 m_outputs;  // for all sounds
    bbool m_haveOutputsChanged;

private:
    u32 m_pauseMask;

public:
    FadeCurves* m_curves;
};

struct AnimationMeshData;
class AnimPatchBankResource;
class AnimSkeletonResource;
class AnimTrackResource;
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

    Object30C();
    virtual ~Object30C();

    bbool LoadSkeleton(AnimSkeletonResource* to, const Path& path, const u32& platform, bbool unk);
    bbool LoadPatchBank(AnimPatchBankResource* to, const Path& path, bbool unk);
    bbool LoadTrack(AnimTrackResource* to, const Path& path, bbool unk);
    void Update();
    void Unk1F9048();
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

    u8 m_unk4[0x4C];
    SmallVector<Animation, 1, 5> m_animations;
    u8 m_unk68[0x4C];
};

class Object324 {
public:
    void SetUnk4(bbool x) { m_unk4 = x; }

    u8 m_unk0[4];
    bbool m_unk4;
};

// Parts of the engine whose classes aren't known yet

class Unk4 {
public:
    virtual ~Unk4();
};

class Object90 {
public:
    Object90();
    ~Object90();

    u8 m_unk0[0xC];
};

// A number for things that have about the same depth
struct RoundedDepth {
    RoundedDepth(f32 depth);

    f32 m_value;
};

// Lines by their depth
class Object94 {
public:
    Object94();
    ~Object94();

    void Add(const ObjectReference& line, const StringId& name, const RoundedDepth& depth);
    void Add(const ObjectReference& line, const StringId& name, f32 depth)
    {
        Add(line, name, RoundedDepth(depth));
    }
    void Remove(const ObjectReference& line);

    u8 m_unk0[0xC];
};

class ObjectCC {
public:
    ObjectCC();
    virtual ~ObjectCC();

    u8 m_unk4[0x28];
};

class HTTPFileServiceProvider {
public:
    virtual ~HTTPFileServiceProvider();
};

// Makes everything that a scene can hold
struct PickableFactory {
    PickableFactory();
    ~PickableFactory() {}

    ObjectFactory m_factory;
};

// Everything the engine's parts share
struct Engine {
    Engine();
    ~Engine();

    void SetLoadedResources(Resources* x) { m_loadedResources = x; }
    void SetMetronomes(MetronomeManager* x) { m_metronomes = x; }
    void SetFeedbackFX(FeedbackFXManager* x) { m_feedbackFX = x; }
    void SetBig(ObjectBig* x);
    void Create();
    void Update();
    void Init();
    void Unk34A5C0();
    void Unk348A60();

    HandleTable* m_handles;
    Unk4* m_unk4;
    GfxAdapter* m_gfx;
    Unk4* m_unkC;
    Unk4* m_unk10;
    Unk4* m_unk14;
    Unk4* m_unk18;
    SystemAdapter* m_system;
    SoundAdapter* m_soundAdapter;
    MicAdapter* m_mic;
    CameraFeed* m_camera;
    FileServer* m_fileServer;
    Object2E8* m_unk30;
    ThreadManager* m_threads;
    SavegameAdapter* m_save;
    TRCManagerAdapter* m_trc;
    KinectAdapter* m_kinect;
    VideoFeedAdapter* m_videoFeed;
    GestureAdapter* m_gestures;
    UserGeneratedContent* m_userContent;
    u32 m_unk50;
    Resources* m_loadedResources;
    u32 m_unk58;
    Object30C* m_unk5C;
    SoundManager* m_sound;
    EventManager* m_events;
    Object68* m_unk68;
    FileManager* m_files;
    u32 m_unk70;
    u32 m_unk74;
    u32 m_unk78;
    Config* m_config;
    GameManager80* m_unk80;
    ObjectStates* m_states;
    Object88* m_unk88;
    ResourceManager* m_resources;
    Object90* m_unk90;
    Object94* m_unk94;
    GameManager* m_game;
    MetronomeManager* m_metronomes;
    SoundSystem* m_soundSystem;
    PickableFactory* m_actorFactory;
    FeedbackFXManager* m_feedbackFX;
    UITextManager* m_textManager;
    ContextIconsManager* m_contextIcons;
    PackManager* m_packs;
    ObjectB8* m_unkB8;
    WorldManager* m_worlds;
    u32 m_unkC0;
    Object300* m_unkC4;
    Object2EC* m_unkC8;
    ObjectCC* m_unkCC;
    Localisation* m_localisation;
    Object2F4* m_unkD4;
    InstallManager* m_installManager;
    HTTPFileServiceProvider* m_httpFiles;
    OnlineAdapter* m_online;
    ObjectE4* m_unkE4;
    RedeemCodeAdapter* m_redeemCodes;
    FileCache* m_fileCache;
    ObjectF0* m_unkF0;
    ObjectF4* m_unkF4;
    f32 m_time;
    f32 m_framesPerSecond;
    f32 m_unk100;
    f32 m_unk104;  // 1 / m_framesPerSecond
    f32 m_frameTime;
    bbool m_initialized;
    u32 m_frame;
    SystemTime m_systemTime;
    u8 m_unk11C[4];
    u32 m_unk120;
    u32 m_unk124;
    u32 m_unk128;
    Vector<Updatable*> m_updated;
};

extern Engine g_engine;

inline bbool SavegameAdapter::IsEnabled()
{
    bbool isEnabled = 0;
    if (m_unk4C && g_engine.m_config->m_save && m_unk24)
        isEnabled = 1;
    return isEnabled;
}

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

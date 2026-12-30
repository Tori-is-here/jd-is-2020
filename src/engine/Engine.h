#ifndef ENGINE_ENGINE_H
#define ENGINE_ENGINE_H

#include "CameraFeed.h"
#include "Color.h"
#include "CommandArgs.h"
#include "List.h"
#include "ObjectFactory.h"
#include "ObjectReference.h"
#include "Path.h"
#include "Plane.h"
#include "Random.h"
#include "Singleton.h"
#include "SoundHandle.h"
#include "SystemAdapter.h"
#include "Tree.h"
#include "Thread.h"
#include "ThreadFactory.h"
#include "Vec.h"

#include <revolution/os.h>

namespace engine {

class View;

class BaseFile;
class FileManager;
class FileServer;
class FogBox;
class Actor;
class FxDescriptor;
class FxDescriptorReference;
struct FxEffect;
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
class Object2F0;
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
class SceneManager;
class SoundComponent;
struct SoundDescriptor_Template;
class SoundManager;
class Texture;
class Music;

inline SceneManager* GetScenes() ALWAYS_INLINE;
inline SceneManager* GetScenes() { return Singleton<SceneManager>::s_instance; }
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
inline Object2F0* GetUnk2F0() ALWAYS_INLINE;
inline Object2F0* GetUnk2F0() { return Singleton<Object2F0>::s_instance; }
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
    u8 m_unk8C[0x38];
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
    u8 m_unk1DC[0x44];
    String8 m_gameLog;
    String8 m_appPath;
};

class Writer;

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
        const Plane* plane = m_planes;
        for (s32 i = 0; i < c_planeCount; ++i, ++plane)
        {
            if (Dot(plane->GetNearest(box), plane->GetNormal()) > plane->GetDistance())
                return 0;
        }
        return 1;
    }

    static const s32 c_planeCount = 5;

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
    Plane m_planes[c_planeCount];  // the sides of what can be seen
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
    void SetWorld(void* x) { m_unkBC = x; }
    void SetReflection(const Reflection& x) { m_reflection = x; }
    Camera* GetCamera() { return m_camera; }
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
    u8 m_unk88[0x34];
    void* m_unkBC;
    Reflection m_reflection;
    u8 m_unkDC[4];
    bbool m_visible;

    static View* s_main;
    static View* s_remote;
    static View* s_current;
    static Vector<View*> s_views[2];
};

// The bits of all these
u32 GetViewMask(const Vector<View*>& views);

class ObjectReference;
class PostProcessParameters;
class Primitive;
class World;

class WorldList {
public:
    void* GetActive();
    // Changes the picture in the views after what is at the depth
    void AddPostProcess(void* views, PostProcessParameters* parameters, f32 depth, const ObjectReference& object, World* world);
    void AddMesh(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, World* world);
    void Unk2AFC4C(void* views, Primitive* primitive, f32 depth, const ObjectReference& object, World* world);
    void Shutdown();

    u32 m_unk0;
};

class VertexBuffer;

// Gives access to the memory of the buffers
class VertexBufferManager {
public:
    void Lock(VertexBuffer* buffer, void*& data);
    void Unlock(VertexBuffer* buffer);

private:
    u32 m_unk0;
};

class GfxAdapter {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void ClearView(View* view) = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual void Unk2C() = 0;
    virtual void Unk30() = 0;
    virtual void Unk34() = 0;
    virtual void Unk38() = 0;
    virtual void Unk3C() = 0;
    virtual void Unk40() = 0;
    virtual void Unk44() = 0;
    virtual void Unk48() = 0;
    virtual void Shutdown() = 0;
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
    virtual void UnkAC() = 0;
    virtual void UnkB0() = 0;
    virtual void UnkB4() = 0;
    virtual void UnkB8() = 0;
    virtual void UnkBC() = 0;
    virtual void UnkC0() = 0;
    virtual void UnkC4() = 0;
    virtual void UnkC8() = 0;
    virtual void UnkCC() = 0;
    virtual void UnkD0() = 0;
    virtual void UnkD4() = 0;
    virtual void UnkD8() = 0;
    virtual void UnkDC() = 0;
    virtual void UnkE0() = 0;
    virtual void UnkE4() = 0;
    virtual void UnkE8() = 0;
    virtual void UnkEC() = 0;
    virtual void UnkF0() = 0;
    virtual void UnkF4() = 0;
    virtual void UnkF8() = 0;
    virtual void UnkFC() = 0;
    virtual void Unk100() = 0;
    virtual void Unk104() = 0;
    virtual void Unk108() = 0;
    virtual void Unk10C() = 0;
    virtual void Unk110() = 0;
    virtual void Unk114() = 0;
    virtual void Unk118() = 0;
    virtual void Unk11C() = 0;
    virtual void Unk120() = 0;
    virtual void BeginFrame() = 0;
    virtual void EndFrame() = 0;
    virtual void BeginView() = 0;
    virtual void EndView() = 0;
    virtual void Unk134(View* view) = 0;
    virtual void Unk138(View* view) = 0;
    virtual void Unk13C() = 0;
    virtual void Unk140() = 0;
    virtual void Unk144() = 0;
    virtual void Unk148() = 0;
    virtual void Unk14C() = 0;
    virtual void Unk150() = 0;
    virtual bbool IsDeviceLost() = 0;
    virtual void Unk158() = 0;
    virtual void Unk15C() = 0;
    virtual void Unk160() = 0;
    virtual void Unk164() = 0;
    virtual void Unk168() = 0;
    virtual void Unk16C() = 0;
    virtual void Unk170() = 0;
    virtual void Unk174() = 0;
    virtual void Unk178() = 0;
    virtual void Unk17C() = 0;
    virtual void Unk180() = 0;
    virtual void Unk184() = 0;
    virtual void Unk188() = 0;
    virtual void Unk18C() = 0;
    virtual String8 GetName() const = 0;
    virtual void Unk194() = 0;
    virtual void Unk198() = 0;
    virtual void Unk19C() = 0;
    virtual void Unk1A0() = 0;
    virtual void Unk1A4() = 0;
    virtual void Unk1A8() = 0;
    virtual void Unk1AC() = 0;
    virtual void Unk1B0() = 0;
    virtual void Unk1B4() = 0;
    virtual void Unk1B8() = 0;
    virtual void Unk1BC() = 0;
    virtual void Unk1C0() = 0;
    virtual void Unk1C4() = 0;
    virtual void Unk1C8() = 0;
    virtual void Unk1CC() = 0;
    virtual void Unk1D0() = 0;
    virtual void Unk1D4() = 0;
    virtual void Unk1D8() = 0;
    virtual void Unk1DC() = 0;
    virtual void Unk1E0() = 0;
    virtual void Unk1E4() = 0;
    virtual void Unk1E8() = 0;
    virtual void Unk1EC() = 0;
    virtual void Unk1F0() = 0;
    virtual void Unk1F4() = 0;
    virtual void Unk1F8() = 0;
    virtual void Unk1FC() = 0;
    virtual void Unk200() = 0;
    virtual void Unk204() = 0;
    virtual void Unk208() = 0;
    virtual void Unk20C() = 0;
    virtual void Unk210() = 0;
    virtual void Unk214() = 0;
    virtual void Unk218() = 0;
    virtual void Unk21C() = 0;
    virtual void Unk220() = 0;
    virtual void Unk224() = 0;
    virtual void Unk228() = 0;
    virtual void Unk22C() = 0;
    virtual void Unk230() = 0;
    virtual void Unk234() = 0;
    virtual void Unk238() = 0;
    virtual void Unk23C() = 0;
    virtual void Unk240() = 0;
    virtual void Unk244() = 0;
    virtual void Unk248() = 0;
    virtual void Unk24C() = 0;
    virtual void Unk250() = 0;
    virtual void Unk254() = 0;
    virtual void Unk258() = 0;
    virtual void Unk25C() = 0;
    virtual void Unk260() = 0;
    virtual void Unk264() = 0;
    virtual void Unk268() = 0;
    virtual void Unk26C() = 0;
    virtual void Unk270() = 0;
    virtual void Unk274() = 0;
    virtual void Unk278() = 0;
    virtual void Unk27C() = 0;
    virtual void Unk280() = 0;
    virtual void Unk284() = 0;
    virtual void Unk288() = 0;
    virtual void Unk28C() = 0;
    virtual void Unk290() = 0;
    virtual void Unk294() = 0;

    void SetStats(bbool x) { m_stats = x; }
    f32 GetFramesPerSecond() const { return m_framesPerSecond; }
    u32 GetWidth() const { return m_width; }
    u32 GetHeight() const { return m_height; }
    void SetBackground(const Color& x) { m_background = x; }
    bbool GetUnk464() const { return m_unk464; }
    void Unk1DDF94();
    bbool Unk1DC2C8(View* view);
    void Unk1DC36C(View* view);
    void Unk1DC3BC(View* view);
    void Unk1DC8EC(View* view);
    void Unk1DD080(View* view);
    // The one with the highest depth is used
    void SetClearColor(const Color& color, f32 depth);
    void SetFrontLightColor(const Color& color, f32 depth);
    void SetBackLightColor(const Color& color, f32 depth);
    void Unk1DBD3C(View* view);

    u8 m_unk4[0x318];
    struct Unk31C {
        void Unk25071C();
        void AddFogBox(const FogBox& x);
        u8 m_unk0[0x148];
    } m_unk31C;
    bbool m_unk464;
    u8 m_unk468[0x38];
    VertexBufferManager m_buffers;
    u8 m_unk4A4[0xE4];
    u32 m_width;
    u32 m_height;
    u8 m_unk590[8];
    WorldList m_worlds;
    u8 m_unk59C[0xD4];
    f32 m_framesPerSecond;
    bbool m_stats;
    u8 m_unk678[0x98];
    Color m_background;
};

class InputAdapter {
public:
    virtual void Unk08() = 0;
    virtual bbool Init(u32 unk) = 0;
};

class FileServer {
public:
    virtual void Unk08() = 0;
    virtual void Init() = 0;
    virtual void Mount(const Path& path, u32 unk1, u32 unk2, u32 unk3) = 0;
    virtual void Unmount(const Path& path) = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual bbool Exists(const Path& path) = 0;
    virtual void Unk2C() = 0;
    virtual BaseFile* Open(const Path& path, u32 mode) = 0;
    virtual void Unk34() = 0;
    virtual void Unk38() = 0;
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
    void OnTemplateUsed(u32 id);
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

class ObjectA8 {
public:
    ObjectA8();
    void Init();
    // The effects that a list needs from others
    void FindDescriptors(const Vector<FxEffect>& effects, Vector<FxDescriptor*>& descriptors);
    void ReleaseDescriptors(const Vector<FxEffect>& effects);
    FxDescriptorReference* GetDescriptor(Actor* actor, u32 owner);
    void ReleaseDescriptor(Actor* actor, FxDescriptorReference* descriptor);

    u8 m_unk0[0xC0];
};

class ObjectAC {
public:
    void Init();
};

class ObjectB0 {
public:
    void Init();
    void Update();
};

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

// The data that the scenes' objects had at the start
class ObjectStates {
public:
    struct State {
        Archive* m_saved;
        u32 m_unk4;
        Archive* m_initial;
    };

    State* Find(const Pickable* object);
    bbool Contains(const Pickable* object);
    void Unk1C3318(Pickable* object);
    void Unk1C2CC8(Pickable* object);
};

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
    u8 m_unk2A4[0x2D0 - sizeof(ObjectFactory)];
    ObjectFactory m_factory;
};

class GameManager {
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

class SceneManager {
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
    virtual void Unk9C() = 0;
    virtual void UnkA0() = 0;
    virtual void UnkA4() = 0;
    virtual void UnkA8() = 0;
    virtual void UnkAC() = 0;
    virtual void UnkB0() = 0;
    virtual void UnkB4() = 0;
    virtual void UnkB8() = 0;
    virtual void SetFrameTime(f32 time) = 0;

    void SetGame(GameManager* game, bbool unk);
    void Unk1E4808();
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

    void Unk651A2C();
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

class Object2F0 {
public:
    virtual ~Object2F0() {}

    void SetUnkC(u32 x);
    void Update(f32 time);
    void Draw();
    void Unk1E4F6C();
    void Unk1E4E80();
    void Add(PleoComponent* x);
    void Remove(PleoComponent* x);
    void Add(PleoTextureGraphicComponent* x);
    void Remove(PleoTextureGraphicComponent* x);
    // The video of the component's channel
    void Show(PleoTextureGraphicComponent* x);
    void Hide(PleoTextureGraphicComponent* x);

    u8 m_unk4[8];
    u32 m_unkC;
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
    void Init();
};

// Most names are guesses
// The categories of sounds. The names are guesses
class SoundCategories {
public:
    // Its index, or -1
    s32 Find(StringId name) const;
};

class SoundManager {
public:
    void Init();
    void SetVolume(f32 decibels);
    void SetMusicVolume(u32 music, f32 volume);
    // The sounds are ready, but silent until they are started
    SoundHandle Play(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk, f32 unk2);
    SoundHandle PlayStream(Texture* resource, ObjectReference actor, SoundComponent* component, u32 unk);
    void Start(SoundHandle sound);
    void Start(SoundHandle sound, const SoundFade& fade);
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
    u8 m_unk90[0x3C];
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
    Cell* GetParent() const { return m_parent; }

private:
    u8 m_unk0[0x18];
    Cell* m_parent;
};

class CellTree {
public:
    void Attach(Cell* parent, Cell* child);
    void Detach(Cell* parent, Cell* child);
    Vector<View*>& GetViews(u32 i);
};

class Object328 {
public:
    CellTree& GetCells() { return m_cells; }

    void Remove(Pickable* object, bbool unk);
    void Init();
    void BeginFrame();
    void Update(f32 time);
    void EndFrame();
    void Draw();
    void Unk34121C();
    void Unk34351C();
    void Unk3437F4();

private:
    u8 m_unk0[0x120];
    CellTree m_cells;
};

// Everything the engine's parts share
struct Engine {
    void SetWorld54(World23* x) { m_unk54 = x; }
    void SetScheduler(Scheduler* x) { m_scheduler = x; }
    void SetUnkA8(ObjectA8* x) { m_unkA8 = x; }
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
    u8 m_unkA0[8];
    ObjectA8* m_unkA8;
    ObjectAC* m_unkAC;
    ObjectB0* m_unkB0;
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

struct Reference {
    u32 m_unk0;
};

class ReferenceTable {
public:
    ReferenceTable();

    void Init();

    static ReferenceTable& Get()
    {
        static ReferenceTable s_table;
        return s_table;
    }

private:
    struct Value {
        u32 m_key;
        List<Reference> m_list;
    };

    ObjectFactory m_factory;
    Tree<Value> m_lists;
    Tree<Reference> m_references;
    bool m_unk60;
    bool m_unk61;
    u32 m_unk64;
};

}  // namespace engine

#endif  // ENGINE_ENGINE_H
